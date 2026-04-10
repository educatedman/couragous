/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#ifndef BRAVE_BROWSER_WORKSPACE_BRAVE_WORKSPACE_SERVICE_H_
#define BRAVE_BROWSER_WORKSPACE_BRAVE_WORKSPACE_SERVICE_H_

#include <optional>
#include <string>
#include <vector>

#include "base/files/file_path.h"
#include "base/memory/raw_ptr.h"
#include "base/values.h"
#include "brave/browser/workspace/brave_workspace.h"
#include "components/keyed_service/core/keyed_service.h"

class Profile;

// Per-profile service that manages saving and restoring named workspaces.
// Workspaces are stored as JSON files under
//   {profile_dir}/workspaces/{sanitized_name}.json
//
// This service handles only file I/O and serialization.  Actual browser window
// creation and tab navigation are handled by the browser-layer command
// brave::RestoreWorkspace() in browser_commands.cc.
class BraveWorkspaceService : public KeyedService {
 public:
  explicit BraveWorkspaceService(Profile* profile);
  ~BraveWorkspaceService() override;

  BraveWorkspaceService(const BraveWorkspaceService&) = delete;
  BraveWorkspaceService& operator=(const BraveWorkspaceService&) = delete;

  // Serializes |workspace| to JSON and writes the result to disk.  Returns
  // false if the write fails.  The caller is responsible for constructing the
  // BraveWorkspace (e.g. by iterating BrowserList).
  bool SaveWorkspace(const BraveWorkspace& workspace);

  // Returns summary information for all saved workspaces, sorted by creation
  // time (most-recent first).
  std::vector<WorkspaceInfo> ListWorkspaces() const;

  // Loads a workspace by name.  Returns std::nullopt if the file does not
  // exist or cannot be parsed.
  std::optional<BraveWorkspace> LoadWorkspace(const std::string& name) const;

  // Deletes the workspace file for |name|.  Returns true if the file was
  // removed (or did not exist).
  bool DeleteWorkspace(const std::string& name);

  // Returns the filesystem path for the workspace file with |name|.
  // Safe to call on any thread once the profile path is known.
  base::FilePath GetWorkspaceFilePath(const std::string& name) const;

  // Returns the directory that contains all workspace JSON files.
  base::FilePath GetWorkspacesDir() const;

  // Blocking I/O helpers intended to run on a thread-pool task.
  // These are static so callers can invoke them after fetching the path from
  // the UI thread, without holding a service pointer on the pool thread.
  static bool WriteWorkspaceToDisk(const BraveWorkspace& workspace,
                                   const base::FilePath& path);
  static std::optional<BraveWorkspace> ReadWorkspaceFromDisk(
      const base::FilePath& path);
  static std::vector<WorkspaceInfo> ListWorkspacesInDir(
      const base::FilePath& dir);

 private:
  // Returns the sanitised filename stem (no extension) for |name|.
  static std::string SanitiseName(const std::string& name);

  base::FilePath WorkspacesDir() const;
  base::FilePath WorkspaceFilePath(const std::string& name) const;

  // Serialize / deserialize helpers.
  static base::DictValue SerializeWorkspace(const BraveWorkspace& workspace);
  static std::optional<BraveWorkspace> DeserializeWorkspace(
      const base::DictValue& dict);

  raw_ptr<Profile> profile_;
};

#endif  // BRAVE_BROWSER_WORKSPACE_BRAVE_WORKSPACE_SERVICE_H_
