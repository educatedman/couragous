/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#ifndef BRAVE_BROWSER_WORKSPACE_BRAVE_WORKSPACE_H_
#define BRAVE_BROWSER_WORKSPACE_BRAVE_WORKSPACE_H_

#include <optional>
#include <string>
#include <vector>

#include "base/time/time.h"
#include "url/gurl.h"

// Data structures representing a saved workspace. A workspace captures the
// state of one or more browser windows (tabs, tab groups, pinned tabs) so it
// can be restored at a later time.

struct WorkspaceTab {
  WorkspaceTab();
  WorkspaceTab(const WorkspaceTab&);
  ~WorkspaceTab();

  GURL url;
  std::u16string title;
  bool pinned = false;
  // Local workspace-scoped group identifier, matches WorkspaceTabGroup::id.
  std::optional<std::string> group_id;
};

struct WorkspaceTabGroup {
  WorkspaceTabGroup();
  WorkspaceTabGroup(const WorkspaceTabGroup&);
  ~WorkspaceTabGroup();

  // Workspace-local identifier used to link tabs to this group.
  std::string id;
  std::u16string name;
  // Stored as the integer value of tab_groups::TabGroupColorId.
  int color = 0;
  bool collapsed = false;
};

struct WorkspaceWindow {
  WorkspaceWindow();
  WorkspaceWindow(const WorkspaceWindow&);
  ~WorkspaceWindow();

  std::vector<WorkspaceTab> tabs;
  std::vector<WorkspaceTabGroup> tab_groups;
  int active_tab_index = 0;
};

struct BraveWorkspace {
  BraveWorkspace();
  BraveWorkspace(const BraveWorkspace&);
  ~BraveWorkspace();

  std::string name;
  base::Time created_at;
  std::vector<WorkspaceWindow> windows;
};

// Lightweight summary returned by ListWorkspaces(), used to populate UI.
struct WorkspaceInfo {
  WorkspaceInfo();
  ~WorkspaceInfo();

  std::string name;
  base::Time created_at;
};

#endif  // BRAVE_BROWSER_WORKSPACE_BRAVE_WORKSPACE_H_
