/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/browser/workspace/brave_workspace_service.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

#include "base/files/file_enumerator.h"
#include "base/files/file_util.h"
#include "base/json/json_reader.h"
#include "base/json/json_writer.h"
#include "base/logging.h"
#include "base/strings/string_util.h"
#include "base/strings/utf_string_conversions.h"
#include "base/time/time.h"
#include "base/values.h"
#include "chrome/browser/profiles/profile.h"
#include "url/gurl.h"

namespace {

constexpr int kWorkspaceVersion = 1;
constexpr char kKeyVersion[] = "version";
constexpr char kKeyName[] = "name";
constexpr char kKeyCreatedAt[] = "created_at";
constexpr char kKeyWindows[] = "windows";
constexpr char kKeyTabs[] = "tabs";
constexpr char kKeyTabGroups[] = "tab_groups";
constexpr char kKeyActiveTabIndex[] = "active_tab_index";
constexpr char kKeyUrl[] = "url";
constexpr char kKeyTitle[] = "title";
constexpr char kKeyPinned[] = "pinned";
constexpr char kKeyGroup[] = "group";
constexpr char kKeyId[] = "id";
constexpr char kKeyColor[] = "color";
constexpr char kKeyCollapsed[] = "collapsed";

}  // namespace

BraveWorkspaceService::BraveWorkspaceService(Profile* profile)
    : profile_(profile) {}

BraveWorkspaceService::~BraveWorkspaceService() = default;

bool BraveWorkspaceService::SaveWorkspace(const BraveWorkspace& workspace) {
  return WriteWorkspaceToDisk(workspace, WorkspaceFilePath(workspace.name));
}

std::vector<WorkspaceInfo> BraveWorkspaceService::ListWorkspaces() const {
  return ListWorkspacesInDir(WorkspacesDir());
}

// static
std::vector<WorkspaceInfo> BraveWorkspaceService::ListWorkspacesInDir(
    const base::FilePath& dir) {
  std::vector<WorkspaceInfo> result;

  if (!base::DirectoryExists(dir)) {
    return result;
  }

  base::FileEnumerator enumerator(dir, /*recursive=*/false,
                                  base::FileEnumerator::FILES,
                                  FILE_PATH_LITERAL("*.json"));
  for (base::FilePath path = enumerator.Next(); !path.empty();
       path = enumerator.Next()) {
    std::string json;
    if (!base::ReadFileToString(path, &json)) {
      continue;
    }

    auto parsed =
        base::JSONReader::ReadDict(json, base::JSON_ALLOW_TRAILING_COMMAS);
    if (!parsed) {
      continue;
    }

    const std::string* name = parsed->FindString(kKeyName);
    const auto* created_at = parsed->Find(kKeyCreatedAt);
    if (!name || !created_at) {
      continue;
    }

    WorkspaceInfo info;
    info.name = *name;
    if (created_at->is_double()) {
      info.created_at = base::Time::FromInternalValue(
          static_cast<int64_t>(created_at->GetDouble()));
    }
    result.push_back(std::move(info));
  }

  // Most-recently created first.
  std::sort(result.begin(), result.end(),
            [](const WorkspaceInfo& a, const WorkspaceInfo& b) {
              return a.created_at > b.created_at;
            });

  return result;
}

std::optional<BraveWorkspace> BraveWorkspaceService::LoadWorkspace(
    const std::string& name) const {
  return ReadWorkspaceFromDisk(WorkspaceFilePath(name));
}

base::FilePath BraveWorkspaceService::GetWorkspaceFilePath(
    const std::string& name) const {
  return WorkspaceFilePath(name);
}

base::FilePath BraveWorkspaceService::GetWorkspacesDir() const {
  return WorkspacesDir();
}

// static
bool BraveWorkspaceService::WriteWorkspaceToDisk(const BraveWorkspace& workspace,
                                                  const base::FilePath& path) {
  if (workspace.name.empty() || workspace.windows.empty()) {
    return false;
  }
  if (!base::CreateDirectory(path.DirName())) {
    LOG(ERROR) << "Failed to create workspaces directory";
    return false;
  }
  base::DictValue dict = SerializeWorkspace(workspace);
  std::string json;
  if (!base::JSONWriter::WriteWithOptions(
          base::Value(std::move(dict)), base::JSONWriter::OPTIONS_PRETTY_PRINT,
          &json)) {
    LOG(ERROR) << "Failed to serialize workspace";
    return false;
  }
  if (!base::WriteFile(path, json)) {
    LOG(ERROR) << "Failed to write workspace file: " << path;
    return false;
  }
  return true;
}

// static
std::optional<BraveWorkspace> BraveWorkspaceService::ReadWorkspaceFromDisk(
    const base::FilePath& path) {
  std::string json;
  if (!base::ReadFileToString(path, &json)) {
    return std::nullopt;
  }
  auto parsed =
      base::JSONReader::ReadDict(json, base::JSON_ALLOW_TRAILING_COMMAS);
  if (!parsed) {
    return std::nullopt;
  }
  return DeserializeWorkspace(*parsed);
}

bool BraveWorkspaceService::DeleteWorkspace(const std::string& name) {
  base::FilePath path = WorkspaceFilePath(name);
  if (!base::PathExists(path)) {
    return true;
  }
  return base::DeleteFile(path);
}

// static
std::string BraveWorkspaceService::SanitiseName(const std::string& name) {
  std::string sanitised;
  sanitised.reserve(name.size());
  for (char c : name) {
    if (base::IsAsciiAlphaNumeric(c) || c == '-' || c == '_') {
      sanitised += base::ToLowerASCII(c);
    } else if (c == ' ') {
      sanitised += '-';
    }
    if (sanitised.size() >= 64) {
      break;
    }
  }
  if (sanitised.empty()) {
    sanitised = "workspace";
  }
  return sanitised;
}

base::FilePath BraveWorkspaceService::WorkspacesDir() const {
  return profile_->GetPath().AppendASCII("workspaces");
}

base::FilePath BraveWorkspaceService::WorkspaceFilePath(
    const std::string& name) const {
  return WorkspacesDir().AppendASCII(SanitiseName(name) + ".json");
}

// static
base::DictValue BraveWorkspaceService::SerializeWorkspace(
    const BraveWorkspace& workspace) {
  base::DictValue dict;
  dict.Set(kKeyVersion, kWorkspaceVersion);
  dict.Set(kKeyName, workspace.name);
  dict.Set(kKeyCreatedAt,
           static_cast<double>(workspace.created_at.ToInternalValue()));

  base::ListValue windows_list;
  for (const auto& window : workspace.windows) {
    base::DictValue window_dict;
    window_dict.Set(kKeyActiveTabIndex, window.active_tab_index);

    base::ListValue groups_list;
    for (const auto& group : window.tab_groups) {
      base::DictValue group_dict;
      group_dict.Set(kKeyId, group.id);
      group_dict.Set(kKeyName, base::UTF16ToUTF8(group.name));
      group_dict.Set(kKeyColor, group.color);
      group_dict.Set(kKeyCollapsed, group.collapsed);
      groups_list.Append(std::move(group_dict));
    }
    window_dict.Set(kKeyTabGroups, std::move(groups_list));

    base::ListValue tabs_list;
    for (const auto& tab : window.tabs) {
      base::DictValue tab_dict;
      tab_dict.Set(kKeyUrl, tab.url.spec());
      tab_dict.Set(kKeyTitle, base::UTF16ToUTF8(tab.title));
      tab_dict.Set(kKeyPinned, tab.pinned);
      if (tab.group_id) {
        tab_dict.Set(kKeyGroup, *tab.group_id);
      }
      tabs_list.Append(std::move(tab_dict));
    }
    window_dict.Set(kKeyTabs, std::move(tabs_list));

    windows_list.Append(std::move(window_dict));
  }
  dict.Set(kKeyWindows, std::move(windows_list));

  return dict;
}

// static
std::optional<BraveWorkspace> BraveWorkspaceService::DeserializeWorkspace(
    const base::DictValue& dict) {
  const std::optional<int> version = dict.FindInt(kKeyVersion);
  if (!version.has_value() || *version != kWorkspaceVersion) {
    return std::nullopt;
  }

  const std::string* name = dict.FindString(kKeyName);
  if (!name) {
    return std::nullopt;
  }

  BraveWorkspace workspace;
  workspace.name = *name;

  const auto* created_at = dict.Find(kKeyCreatedAt);
  if (created_at && created_at->is_double()) {
    workspace.created_at = base::Time::FromInternalValue(
        static_cast<int64_t>(created_at->GetDouble()));
  }

  const base::ListValue* windows_list = dict.FindList(kKeyWindows);
  if (!windows_list) {
    return std::nullopt;
  }

  for (const auto& window_value : *windows_list) {
    const base::DictValue* window_dict = window_value.GetIfDict();
    if (!window_dict) {
      continue;
    }

    WorkspaceWindow window;
    window.active_tab_index =
        window_dict->FindInt(kKeyActiveTabIndex).value_or(0);

    const base::ListValue* groups_list = window_dict->FindList(kKeyTabGroups);
    if (groups_list) {
      for (const auto& group_value : *groups_list) {
        const base::DictValue* group_dict = group_value.GetIfDict();
        if (!group_dict) {
          continue;
        }
        const std::string* id = group_dict->FindString(kKeyId);
        const std::string* group_name = group_dict->FindString(kKeyName);
        if (!id || !group_name) {
          continue;
        }
        WorkspaceTabGroup group;
        group.id = *id;
        group.name = base::UTF8ToUTF16(*group_name);
        group.color = group_dict->FindInt(kKeyColor).value_or(0);
        group.collapsed = group_dict->FindBool(kKeyCollapsed).value_or(false);
        window.tab_groups.push_back(std::move(group));
      }
    }

    const base::ListValue* tabs_list = window_dict->FindList(kKeyTabs);
    if (!tabs_list) {
      continue;
    }
    for (const auto& tab_value : *tabs_list) {
      const base::DictValue* tab_dict = tab_value.GetIfDict();
      if (!tab_dict) {
        continue;
      }
      const std::string* url_str = tab_dict->FindString(kKeyUrl);
      if (!url_str) {
        continue;
      }
      GURL url(*url_str);
      if (!url.is_valid()) {
        continue;
      }
      WorkspaceTab tab;
      tab.url = url;
      const std::string* title = tab_dict->FindString(kKeyTitle);
      if (title) {
        tab.title = base::UTF8ToUTF16(*title);
      }
      tab.pinned = tab_dict->FindBool(kKeyPinned).value_or(false);
      const std::string* group = tab_dict->FindString(kKeyGroup);
      if (group) {
        tab.group_id = *group;
      }
      window.tabs.push_back(std::move(tab));
    }

    if (!window.tabs.empty()) {
      workspace.windows.push_back(std::move(window));
    }
  }

  return workspace;
}
