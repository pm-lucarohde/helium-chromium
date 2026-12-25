// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

#include "components/helium_shields/list_fetcher.h"

#include <algorithm>
#include <optional>
#include <utility>

#include "base/barrier_callback.h"
#include "base/check.h"
#include "base/containers/to_vector.h"
#include "base/files/file_enumerator.h"
#include "base/files/file_util.h"
#include "base/files/important_file_writer.h"
#include "base/functional/bind.h"
#include "base/functional/callback_helpers.h"
#include "base/json/json_reader.h"
#include "base/json/json_writer.h"
#include "base/json/values_util.h"
#include "base/logging.h"
#include "base/strings/string_number_conversions.h"
#include "base/strings/string_util.h"
#include "base/task/thread_pool.h"
#include "base/time/time.h"
#include "base/values.h"
#include "components/helium_shields/list_preprocessor.h"
#include "net/base/load_flags.h"
#include "net/base/net_errors.h"
#include "net/http/http_request_headers.h"
#include "net/http/http_response_headers.h"
#include "net/http/http_status_code.h"
#include "net/traffic_annotation/network_traffic_annotation.h"
#include "services/network/public/cpp/resource_request.h"
#include "services/network/public/cpp/shared_url_loader_factory.h"
#include "services/network/public/cpp/simple_url_loader.h"
#include "services/network/public/mojom/url_response_head.mojom.h"

namespace helium_shields {

namespace {

// How often to look for bundles that are due, and when they are.
constexpr base::TimeDelta kCheckInterval = base::Minutes(15);
constexpr base::TimeDelta kUpdateInterval = base::Hours(12);

constexpr int64_t kMaxSourceSize = 32 * 1024 * 1024;

constexpr base::FilePath::CharType kStateFile[] =
    FILE_PATH_LITERAL("state.json");

constexpr net::NetworkTrafficAnnotationTag kTrafficAnnotation =
    net::DefineNetworkTrafficAnnotation("helium_shields_list_fetcher", R"(
      semantics {
        sender: "Helium Shields"
        description:
          "Downloads the enabled filter lists from the servers of their "
          "publishers."
        trigger: "Browser startup, and twice a day while it is running."
        data: "None, besides what every request carries."
        destination: WEBSITE
      }
      policy {
        cookies_allowed: NO
        setting: "Filter lists can be turned off in the Shields settings."
        policy_exception_justification: "Not implemented."
      })");

// What came back for one source
struct Fetched {
  size_t index = 0;
  // Empty if the source didn't change or couldn't be downloaded
  base::FilePath download;
  std::string etag;
  bool failed = false;
};

// Overwritten by the next download, so nothing piles up if a job is dropped.
base::FilePath DownloadPath(const base::FilePath& bundle_directory,
                            size_t index) {
  return bundle_directory.AppendASCII("download-" +
                                      base::NumberToString(index));
}

base::FilePath SourcePath(const base::FilePath& directory, size_t index) {
  return directory.AppendASCII("source-" + base::NumberToString(index));
}

// Error pages with status 200 must not replace a working list.
bool IsPlausible(std::string_view body) {
  std::string_view start =
      base::TrimWhitespaceASCII(body, base::TRIM_LEADING).substr(0, 16);
  return !start.empty() && base::IsStringUTF8(body) &&
         !base::StartsWith(start, "<!doctype",
                           base::CompareCase::INSENSITIVE_ASCII) &&
         !base::StartsWith(start, "<html",
                           base::CompareCase::INSENSITIVE_ASCII);
}

}  // namespace

struct ListFetcher::State {
  // Directory of the current version, empty if there is none
  base::FilePath directory;
  base::Time checked;
  std::vector<std::string> urls;
  std::vector<std::string> etags;
};

struct ListFetcher::Entry {
  Bundle bundle;
  State state;
  bool loaded = false;
  std::unique_ptr<Job> job;
};

ListFetcher::Bundle::Bundle() = default;
ListFetcher::Bundle::Bundle(Bundle&&) = default;
ListFetcher::Bundle& ListFetcher::Bundle::operator=(Bundle&&) = default;
ListFetcher::Bundle::~Bundle() = default;

// Downloads all sources of a bundle and writes a new version of it if any of
// them changed.
class ListFetcher::Job {
 public:
  using DoneCallback = base::OnceCallback<void(bool success, State state)>;

  Job(network::SharedURLLoaderFactory* url_loader_factory,
      scoped_refptr<base::SequencedTaskRunner> file_task_runner,
      base::FilePath bundle_directory,
      const Bundle& bundle,
      const State& state,
      DoneCallback callback)
      : file_task_runner_(std::move(file_task_runner)),
        bundle_directory_(std::move(bundle_directory)),
        file_name_(bundle.file_name),
        merge_(bundle.merge),
        preprocess_(bundle.preprocess),
        old_state_(state),
        callback_(std::move(callback)) {
    for (const GURL& source : bundle.sources) {
      urls_.push_back(source.spec());
    }
    file_task_runner_->PostTaskAndReplyWithResult(
        FROM_HERE, base::BindOnce(&base::CreateDirectory, bundle_directory_),
        base::BindOnce(&Job::FetchAll, weak_factory_.GetWeakPtr(),
                       base::WrapRefCounted(url_loader_factory),
                       bundle.sources));
  }

 private:
  // Returns the position of a source in the current version
  std::optional<size_t> OldIndex(size_t index) const {
    if (old_state_.directory.empty()) {
      return std::nullopt;
    }
    for (size_t i = 0; i < old_state_.urls.size(); ++i) {
      if (old_state_.urls[i] == urls_[index]) {
        return i;
      }
    }
    return std::nullopt;
  }

  // A missing directory lets the downloads fail.
  void FetchAll(
      scoped_refptr<network::SharedURLLoaderFactory> url_loader_factory,
      const std::vector<GURL>& sources,
      bool directory_exists) {
    auto barrier = base::BarrierCallback<Fetched>(
        sources.size(),
        base::BindOnce(&Job::OnAllFetched, weak_factory_.GetWeakPtr()));
    for (size_t i = 0; i < sources.size(); ++i) {
      Fetch(url_loader_factory.get(), sources[i], i, barrier);
    }
  }

  void Fetch(network::SharedURLLoaderFactory* url_loader_factory,
             const GURL& url,
             size_t index,
             base::RepeatingCallback<void(Fetched)> done) {
    auto request = std::make_unique<network::ResourceRequest>();
    request->url = url;
    request->credentials_mode = network::mojom::CredentialsMode::kOmit;
    request->load_flags = net::LOAD_DISABLE_CACHE;
    std::optional<size_t> old_index = OldIndex(index);
    if (old_index && !old_state_.etags[*old_index].empty()) {
      request->headers.SetHeader(net::HttpRequestHeaders::kIfNoneMatch,
                                 old_state_.etags[*old_index]);
    }
    auto loader = network::SimpleURLLoader::Create(std::move(request),
                                                   kTrafficAnnotation);
    loader->SetRetryOptions(
        2, network::SimpleURLLoader::RETRY_ON_NETWORK_CHANGE |
               network::SimpleURLLoader::RETRY_ON_5XX);
    loader->SetTimeoutDuration(base::Minutes(2));
    auto* loader_ptr = loader.get();
    loaders_.push_back(std::move(loader));
    loader_ptr->DownloadToFile(
        url_loader_factory,
        base::BindOnce(&Job::OnFetched, weak_factory_.GetWeakPtr(), index,
                       loader_ptr, std::move(done)),
        DownloadPath(bundle_directory_, index), kMaxSourceSize);
  }

  void OnFetched(size_t index,
                 network::SimpleURLLoader* loader,
                 base::RepeatingCallback<void(Fetched)> done,
                 base::FilePath download) {
    Fetched result;
    result.index = index;
    const auto* info = loader->ResponseInfo();
    const auto* headers = info ? info->headers.get() : nullptr;
    if (headers && headers->response_code() == net::HTTP_NOT_MODIFIED) {
      done.Run(std::move(result));
      return;
    }
    if (!download.empty()) {
      result.download = std::move(download);
      result.etag =
          headers ? headers->GetNormalizedHeader("ETag").value_or("") : "";
    } else {
      LOG(WARNING) << "Couldn't download " << urls_[index] << ": "
                   << net::ErrorToString(loader->NetError());
      result.failed = true;
    }
    done.Run(std::move(result));
  }

  void OnAllFetched(std::vector<Fetched> results) {
    file_task_runner_->PostTaskAndReplyWithResult(
        FROM_HERE,
        base::BindOnce(&Job::Commit, bundle_directory_, file_name_, merge_,
                       preprocess_, urls_, old_state_, std::move(results)),
        base::BindOnce(&Job::OnCommitted, weak_factory_.GetWeakPtr()));
  }

  void OnCommitted(std::pair<bool, State> result) {
    std::move(callback_).Run(result.first, std::move(result.second));
  }

  static std::pair<bool, State> Commit(const base::FilePath& bundle_directory,
                                       const std::string& file_name,
                                       bool merge,
                                       bool preprocess,
                                       const std::vector<std::string>& urls,
                                       const State& old_state,
                                       std::vector<Fetched> results);

  std::vector<std::string> urls_;
  scoped_refptr<base::SequencedTaskRunner> file_task_runner_;
  const base::FilePath bundle_directory_;
  const std::string file_name_;
  const bool merge_;
  const bool preprocess_;
  const State old_state_;
  DoneCallback callback_;
  std::vector<std::unique_ptr<network::SimpleURLLoader>> loaders_;
  base::WeakPtrFactory<Job> weak_factory_{this};
};

namespace {

bool WriteState(const base::FilePath& bundle_directory,
                const base::FilePath& directory,
                base::Time checked,
                const std::vector<std::string>& urls,
                const std::vector<std::string>& etags) {
  base::ListValue sources;
  for (size_t i = 0; i < urls.size(); ++i) {
    sources.Append(
        base::DictValue().Set("url", urls[i]).Set("etag", etags[i]));
  }
  auto state = base::DictValue()
                   .Set("version", directory.BaseName().AsUTF8Unsafe())
                   .Set("checked", base::TimeToValue(checked))
                   .Set("sources", std::move(sources));
  std::optional<std::string> json = base::WriteJson(state);
  return json && base::ImportantFileWriter::WriteFileAtomically(
                     bundle_directory.Append(kStateFile), *json);
}

}  // namespace

// static
std::pair<bool, ListFetcher::State> ListFetcher::Job::Commit(
    const base::FilePath& bundle_directory,
    const std::string& file_name,
    bool merge,
    bool preprocess,
    const std::vector<std::string>& urls,
    const State& old_state,
    std::vector<Fetched> results) {
  std::vector<std::string> bodies(urls.size());
  std::vector<std::string> etags(urls.size());
  bool changed = urls != old_state.urls || old_state.directory.empty();
  bool complete = true;
  bool any = false;
  for (Fetched& result : results) {
    const size_t i = result.index;
    if (!result.download.empty()) {
      const bool usable =
          base::ReadFileToString(result.download, &bodies[i]) &&
          IsPlausible(bodies[i]);
      base::DeleteFile(result.download);
      if (usable) {
        etags[i] = std::move(result.etag);
        changed = true;
        any = true;
        continue;
      }
      LOG(WARNING) << "Not a list: " << urls[i];
      bodies[i].clear();
      result.failed = true;
    }
    complete &= !result.failed;
    // Unchanged or unreachable, use the version from last time
    for (size_t old = 0; old < old_state.urls.size(); ++old) {
      if (old_state.urls[old] == urls[i] &&
          base::ReadFileToString(SourcePath(old_state.directory, old),
                                 &bodies[i])) {
        etags[i] = old_state.etags[old];
        any = true;
        break;
      }
    }
  }

  State state = old_state;
  if (!any) {
    return {false, std::move(state)};
  }
  // An incomplete update is due again at the next check
  const base::Time checked = complete ? base::Time::Now() : base::Time();
  if (changed) {
    base::FilePath directory =
        bundle_directory.AppendASCII(base::NumberToString(
            base::Time::Now().ToDeltaSinceWindowsEpoch().InMicroseconds()));
    const base::FilePath files = directory.AppendASCII("1");
    std::string merged;
    bool written = base::CreateDirectory(merge ? directory : files);
    for (size_t i = 0; i < bodies.size() && written; ++i) {
      written = base::WriteFile(SourcePath(directory, i), bodies[i]);
      if (merge) {
        merged += preprocess ? PreprocessList(bodies[i]) : bodies[i];
      } else if (written && !bodies[i].empty()) {
        written = base::WriteFile(
            files.AppendASCII(GURL(urls[i]).ExtractFileName()), bodies[i]);
      }
    }
    if (written && merge) {
      written = base::WriteFile(directory.AppendASCII(file_name), merged);
    }
    if (!written) {
      base::DeletePathRecursively(directory);
      return {false, std::move(state)};
    }
    state.directory = std::move(directory);
  }
  state.urls = urls;
  state.etags = std::move(etags);
  state.checked = checked;
  if (!WriteState(bundle_directory, state.directory, state.checked, state.urls,
                  state.etags)) {
    return {false, std::move(state)};
  }
  return {complete, std::move(state)};
}

// static
ListFetcher& ListFetcher::GetInstance() {
  static base::NoDestructor<ListFetcher> instance;
  return *instance;
}

ListFetcher::ListFetcher()
    : file_task_runner_(base::ThreadPool::CreateSequencedTaskRunner(
          {base::MayBlock(), base::TaskPriority::USER_VISIBLE,
           base::TaskShutdownBehavior::SKIP_ON_SHUTDOWN})) {}

ListFetcher::~ListFetcher() = default;

void ListFetcher::Start(
    scoped_refptr<network::SharedURLLoaderFactory> url_loader_factory,
    const base::FilePath& directory) {
  DCHECK_CALLED_ON_VALID_SEQUENCE(sequence_checker_);
  if (url_loader_factory_) {
    return;
  }
  url_loader_factory_ = std::move(url_loader_factory);
  directory_ = directory;
  for (const auto& [id, entry] : entries_) {
    Load(id);
  }
  timer_.Start(FROM_HERE, kCheckInterval,
               base::BindRepeating(&ListFetcher::CheckForUpdates,
                                   base::Unretained(this)));
}

void ListFetcher::Register(Bundle bundle) {
  DCHECK_CALLED_ON_VALID_SEQUENCE(sequence_checker_);
  CHECK(!bundle.id.empty() &&
        base::ContainsOnlyChars(bundle.id,
                                "abcdefghijklmnopqrstuvwxyz0123456789_-"));
  const std::string id = bundle.id;
  std::erase_if(bundle.sources,
                [](const GURL& url) { return !url.SchemeIs("https"); });
  auto& entry = entries_[id];
  entry = std::make_unique<Entry>();
  entry->bundle = std::move(bundle);
  if (url_loader_factory_) {
    Load(id);
  }
}

void ListFetcher::Unregister(const std::string& id) {
  DCHECK_CALLED_ON_VALID_SEQUENCE(sequence_checker_);
  if (entries_.erase(id) && !directory_.empty()) {
    file_task_runner_->PostTask(
        FROM_HERE, base::BindOnce(base::IgnoreResult(
                                      &base::DeletePathRecursively),
                                  directory_.AppendASCII(id)));
  }
}

void ListFetcher::UpdateNow(base::OnceCallback<void(bool)> callback) {
  DCHECK_CALLED_ON_VALID_SEQUENCE(sequence_checker_);
  if (!url_loader_factory_) {
    std::move(callback).Run(false);
    return;
  }
  auto barrier = base::BarrierCallback<bool>(
      entries_.size(),
      base::BindOnce(
          [](base::OnceCallback<void(bool)> callback,
             std::vector<bool> results) {
            std::move(callback).Run(!std::ranges::contains(results, false));
          },
          std::move(callback)));
  // Finished jobs replace entries, so don't iterate over the map itself
  auto ids = base::ToVector(entries_, [](const auto& it) { return it.first; });
  for (const std::string& id : ids) {
    StartJob(id, barrier);
  }
}

void ListFetcher::Load(const std::string& id) {
  auto read = [](const base::FilePath& bundle_directory,
                 const std::string& file_name) {
    State state;
    std::string json;
    if (base::ReadFileToString(bundle_directory.Append(kStateFile), &json)) {
      auto dict = base::JSONReader::ReadDict(json, base::JSON_PARSE_RFC);
      const std::string* version = dict ? dict->FindString("version") : nullptr;
      const base::ListValue* sources =
          dict ? dict->FindList("sources") : nullptr;
      if (version && !version->empty() && sources &&
          base::ContainsOnlyChars(*version, "0123456789")) {
        base::FilePath directory = bundle_directory.AppendASCII(*version);
        // The name is empty for bundles that aren't merged
        if (base::PathExists(directory.AppendASCII(file_name))) {
          state.directory = std::move(directory);
          state.checked =
              base::ValueToTime(dict->Find("checked")).value_or(base::Time());
          for (const base::Value& source : *sources) {
            const auto* source_dict = source.GetIfDict();
            const std::string* url =
                source_dict ? source_dict->FindString("url") : nullptr;
            const std::string* etag =
                source_dict ? source_dict->FindString("etag") : nullptr;
            state.urls.push_back(url ? *url : "");
            state.etags.push_back(etag ? *etag : "");
          }
        }
      }
    }
    // Clean up versions that nobody deleted
    base::FileEnumerator versions(bundle_directory, /*recursive=*/false,
                                  base::FileEnumerator::DIRECTORIES);
    for (base::FilePath path = versions.Next(); !path.empty();
         path = versions.Next()) {
      if (path != state.directory) {
        base::DeletePathRecursively(path);
      }
    }
    return state;
  };
  file_task_runner_->PostTaskAndReplyWithResult(
      FROM_HERE,
      base::BindOnce(read, directory_.AppendASCII(id),
                     entries_[id]->bundle.file_name),
      base::BindOnce(&ListFetcher::OnLoaded, weak_factory_.GetWeakPtr(), id));
}

void ListFetcher::OnLoaded(const std::string& id, State state) {
  DCHECK_CALLED_ON_VALID_SEQUENCE(sequence_checker_);
  auto it = entries_.find(id);
  if (it == entries_.end() || it->second->loaded) {
    return;
  }
  it->second->state = std::move(state);
  it->second->loaded = true;
  if (!it->second->state.directory.empty()) {
    ReadyCallback on_ready = it->second->bundle.on_ready;
    on_ready.Run(it->second->state.directory);
  }
  CheckForUpdates();
}

void ListFetcher::CheckForUpdates() {
  auto ids = base::ToVector(entries_, [](const auto& it) { return it.first; });
  for (const std::string& id : ids) {
    auto it = entries_.find(id);
    if (it == entries_.end() || !it->second->loaded || it->second->job) {
      continue;
    }
    const State& state = it->second->state;
    const auto urls = base::ToVector(
        it->second->bundle.sources, [](const GURL& url) { return url.spec(); });
    const base::Time now = base::Time::Now();
    // A clock that was set back must not stop updates
    if (state.urls != urls || state.checked > now ||
        now - state.checked >= kUpdateInterval) {
      StartJob(id, base::DoNothing());
    }
  }
}

void ListFetcher::StartJob(const std::string& id,
                           base::OnceCallback<void(bool)> callback) {
  auto it = entries_.find(id);
  if (it == entries_.end() || !it->second->loaded || it->second->job ||
      it->second->bundle.sources.empty()) {
    // An update that is already running counts as success
    std::move(callback).Run(it != entries_.end() && it->second->job);
    return;
  }
  Entry& entry = *it->second;
  entry.job = std::make_unique<Job>(
      url_loader_factory_.get(), file_task_runner_, directory_.AppendASCII(id),
      entry.bundle, entry.state,
      base::BindOnce(&ListFetcher::OnJobDone, weak_factory_.GetWeakPtr(), id,
                     std::move(callback)));
}

void ListFetcher::OnJobDone(const std::string& id,
                            base::OnceCallback<void(bool)> callback,
                            bool success,
                            State state) {
  DCHECK_CALLED_ON_VALID_SEQUENCE(sequence_checker_);
  auto it = entries_.find(id);
  if (it != entries_.end()) {
    Entry& entry = *it->second;
    // This runs inside of the job
    base::SequencedTaskRunner::GetCurrentDefault()->DeleteSoon(
        FROM_HERE, std::move(entry.job));
    const bool is_new = state.directory != entry.state.directory;
    entry.state = std::move(state);
    if (is_new) {
      ReadyCallback on_ready = entry.bundle.on_ready;
      on_ready.Run(entry.state.directory);
    }
  }
  std::move(callback).Run(success);
}

}  // namespace helium_shields
