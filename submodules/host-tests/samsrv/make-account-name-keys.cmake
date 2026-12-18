# PROJECT:     LiberNT host-native tests
# LICENSE:     GPL-2.0-or-later (https://spdx.org/licenses/GPL-2.0-or-later)
# PURPOSE:     Generate the SAM account-name fixture from the implementation
# COPYRIGHT:   Copyright 2026 LiberNT

file(READ "${SOURCE}" DOMAIN_SOURCE)
string(FIND "${DOMAIN_SOURCE}" "\nNTSTATUS\nSampCheckAccountNameInDomain(" BEGIN)
if(BEGIN LESS 0)
    message(FATAL_ERROR "Unable to find SampCheckAccountNameInDomain")
endif()
string(SUBSTRING "${DOMAIN_SOURCE}" ${BEGIN} -1 ACCOUNT_NAME_FUNCTION)
string(FIND "${ACCOUNT_NAME_FUNCTION}" "\n}\n" END)
if(END LESS 0)
    message(FATAL_ERROR "Unable to find the end of SampCheckAccountNameInDomain")
endif()
math(EXPR LENGTH "${END} + 3")
string(SUBSTRING "${ACCOUNT_NAME_FUNCTION}" 0 ${LENGTH} ACCOUNT_NAME_FUNCTION)
configure_file("${FIXTURE}" "${OUTPUT}" @ONLY)
