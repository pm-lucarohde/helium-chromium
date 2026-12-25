// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

#ifndef COMPONENTS_HELIUM_SHIELDS_LIST_FETCHER_H_
#define COMPONENTS_HELIUM_SHIELDS_LIST_FETCHER_H_

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "base/component_export.h"
#include "base/files/file_path.h"
#include "base/functional/callback.h"
#include "base/memory/scoped_refptr.h"
#include "base/memory/weak_ptr.h"
#include "base/no_destructor.h"
#include "base/sequence_checker.h"
#include "base/task/sequenced_task_runner.h"
#include "base/timer/timer.h"
#include "url/gurl.h"

namespace network {
class SharedURLLoaderFactory;
}  // namespace network

namespace helium_shields {

// Downloads filter lists from their publishers and keeps them up to date.
//
// Every version of a bundle gets a new directory, because the users of a bundle
// delete the previous directory once they moved on to the next one.
class COMPONENT_EXPORT(HELIUM_SHIELDS) ListFetcher {
 public:
  // Runs with the directory of the bundle, once it is available and after every
  // update.
  using ReadyCallback =
      base::RepeatingCallback<void(const base::FilePath& directory)>;

  struct COMPONENT_EXPORT(HELIUM_SHIELDS) Bundle {
    Bundle();
    Bundle(Bundle&&);
    Bundle& operator=(Bundle&&);
    ~Bundle();

    // Names the directory, only [a-z0-9_-] is allowed.
    std::string id;
    // The sources are merged into a file with this name.
    std::string file_name;
    // If false, every source is kept as "1/<its file name>" instead, which is
    // where Brave's code looks for data files.
    bool merge = true;
    std::vector<GURL> sources;
    ReadyCallback on_ready;
    // Whether to resolve "!#if" directives.
    bool preprocess = true;
  };

  static ListFetcher& GetInstance();

  ListFetcher(const ListFetcher&) = delete;
  ListFetcher& operator=(const ListFetcher&) = delete;

  // Bundles can be registered earlier, they load after this.
  void Start(scoped_refptr<network::SharedURLLoaderFactory> url_loader_factory,
             const base::FilePath& directory);

  void Register(Bundle bundle);
  // Forgets the bundle and deletes its files.
  void Unregister(const std::string& id);

  // Checks all registered bundles for updates. `callback` gets whether every
  // one of them is current afterwards.
  void UpdateNow(base::OnceCallback<void(bool)> callback);

 private:
  friend class base::NoDestructor<ListFetcher>;
  class Job;
  struct State;

  ListFetcher();
  ~ListFetcher();

  void Load(const std::string& id);
  void OnLoaded(const std::string& id, State state);
  void CheckForUpdates();
  void StartJob(const std::string& id, base::OnceCallback<void(bool)> callback);
  void OnJobDone(const std::string& id,
                 base::OnceCallback<void(bool)> callback,
                 bool success,
                 State state);

  struct Entry;
  std::map<std::string, std::unique_ptr<Entry>> entries_;

  scoped_refptr<network::SharedURLLoaderFactory> url_loader_factory_;
  base::FilePath directory_;
  scoped_refptr<base::SequencedTaskRunner> file_task_runner_;
  base::RepeatingTimer timer_;

  SEQUENCE_CHECKER(sequence_checker_);

  base::WeakPtrFactory<ListFetcher> weak_factory_{this};
};

}  // namespace helium_shields

#endif  // COMPONENTS_HELIUM_SHIELDS_LIST_FETCHER_H_
