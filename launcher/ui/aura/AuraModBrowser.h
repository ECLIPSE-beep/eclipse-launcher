// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <functional>

namespace ResourceDownload {
class ResourceDownloadDialog;
class ResourcePage;
}  // namespace ResourceDownload

namespace Aura {
struct ModBrowserActions {
    std::function<void()> manageMods;
    std::function<void()> selectVersion;
};

/// Rearranges the mod download dialog, so that it can be shown as a page
void arrangeModBrowser(ResourceDownload::ResourceDownloadDialog* dialog, const ModBrowserActions& actions);
}  // namespace Aura
