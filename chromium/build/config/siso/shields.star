# -*- bazel-starlark -*-
# Copyright 2026 The Helium Authors
# You can use, redistribute, and/or modify this source code under
# the terms of the GPL-3.0 license that can be found in the LICENSE file.
"""Compiles //brave/chromium_src/foo.cc in place of //foo.cc if it exists."""

load("@builtin//struct.star", "module", "struct")

__OVERRIDES = "../../brave/chromium_src/"

def __override_for(source):
    if source.startswith("../../"):
        return source.replace("../../", __OVERRIDES, 1)
    if source.startswith("gen/"):
        return source.replace("gen/", __OVERRIDES, 1)
    parts = source.split("/")
    if len(parts) > 2 and parts[1] == "gen":
        return __OVERRIDES + "/".join(parts[2:])
    return None

def __evolve(value, **changes):
    fields = {name: getattr(value, name) for name in dir(value)}
    fields.update(changes)
    return struct(**fields)

def __redirect(ctx, cmd):
    """Returns cmd with its source file replaced by the override, if any."""
    index = None
    for i, arg in enumerate(cmd.args):
        if arg in ("-c", "/c"):
            index = i + 1
            break
    if index == None or index >= len(cmd.args):
        return cmd
    override = __override_for(cmd.args[index])
    if not override or not ctx.fs.exists(ctx.fs.canonpath(override)):
        return cmd
    args = list(cmd.args)
    args[index] = override
    inputs = cmd.inputs + [ctx.fs.canonpath(override)]
    ctx.actions.fix(args = args, inputs = inputs)
    return __evolve(cmd, args = args, inputs = inputs)

def __redirect_cc(ctx, cmd):
    __redirect(ctx, cmd)

def __redirect_before(handler):
    def __handler(ctx, cmd):
        return handler(ctx, __redirect(ctx, cmd))

    return __handler

def __configure(step_config, handlers):
    handlers["redirect_cc"] = __redirect_cc
    for rule in step_config["rules"]:
        if not rule["name"].startswith("clang") or "link" in rule["name"]:
            continue
        name = rule.get("handler")
        if not name:
            rule["handler"] = "redirect_cc"
            continue
        if name + "_redirect_cc" not in handlers:
            handlers[name + "_redirect_cc"] = __redirect_before(handlers[name])
        rule["handler"] = name + "_redirect_cc"
    return step_config

shields = module(
    "shields",
    configure = __configure,
)
