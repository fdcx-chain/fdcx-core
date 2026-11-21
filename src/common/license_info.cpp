// Copyright (c) The Bitcoin Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or https://opensource.org/license/mit/.

#include <bitcoin-build-config.h> // IWYU pragma: keep

#include <common/license_info.h>

#include <tinyformat.h>
#include <util/translation.h>

#include <string>

std::string CopyrightHolders(const std::string& strPrefix)
{
    // FDCX: strPrefix is the copyright symbol only (e.g. "Copyright (C) "); each line carries its own year range.
    const int fdcx_start_year = 2026;
    const auto years = [](int a, int b) { return a == b ? strprintf("%i", a) : strprintf("%i-%i", a, b); };
    const auto copyright_devs = strprintf(_(COPYRIGHT_HOLDERS), COPYRIGHT_HOLDERS_SUBSTITUTION).translated;
    std::string strCopyrightHolders = strPrefix + years(fdcx_start_year, COPYRIGHT_YEAR) + " " + copyright_devs;

    // Keep the upstream Bitcoin Core copyright, with its own year range.
    if (copyright_devs.find("Bitcoin Core") == std::string::npos) {
        strCopyrightHolders += "\n" + strPrefix + years(2009, COPYRIGHT_YEAR) + " The Bitcoin Core developers";
    }
    return strCopyrightHolders;
}

std::string LicenseInfo()
{
    const std::string URL_SOURCE_CODE = "<https://github.com/fdcx-chain/fdcx-core>";
    const std::string URL_UPSTREAM = "<https://bitcoincore.org/>";
    const std::string URL_UPSTREAM_SOURCE = "<https://github.com/bitcoin/bitcoin>";

    return CopyrightHolders("Copyright (C) ") + "\n" +
           "\n" +
           strprintf(_("Please contribute if you find %s useful. "
                       "Visit %s for further information about the software."),
                     CLIENT_NAME, "<" CLIENT_URL ">")
               .translated +
           "\n" +
           strprintf(_("The source code is available from %s."), URL_SOURCE_CODE).translated +
           "\n" +
           strprintf(_("%s is based on Bitcoin Core (%s), whose source is available from %s."),
                     CLIENT_NAME, URL_UPSTREAM, URL_UPSTREAM_SOURCE)
               .translated +
           "\n" +
           "\n" +
           _("This is experimental software.") + "\n" +
           strprintf(_("Distributed under the MIT software license, see the accompanying file %s or %s"), "COPYING", "<https://opensource.org/license/MIT>").translated +
           "\n";
}
