# SPDX-FileCopyrightText: 2026 Phosphor Works Team
# SPDX-License-Identifier: GPL-3.0-or-later

# bots_version_header(NAMESPACE): generated/Version.h of the calling bot, with
# NAMESPACE::Version, the project's version.
function(bots_version_header BOT_NAMESPACE)
    configure_file(${PROJECT_SOURCE_DIR}/cmake/Version.h.in ${CMAKE_CURRENT_BINARY_DIR}/generated/Version.h @ONLY)
endfunction()
