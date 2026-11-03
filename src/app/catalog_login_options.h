// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "ui/catalog_login.h"

namespace HackerElite {

struct CatalogLoginData {
    IcuData data;
    CatalogSet catalogs;
    std::unique_ptr<LoginAssets> assets;
    std::unique_ptr<CatalogLogin> scene;
};

std::unique_ptr<CatalogLoginData> loadCatalogLogin(int argc, char *const argv[], int first);

} // namespace HackerElite
