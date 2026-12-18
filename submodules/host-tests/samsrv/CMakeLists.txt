# PROJECT:     LiberNT host-native tests
# LICENSE:     GPL-2.0-or-later (https://spdx.org/licenses/GPL-2.0-or-later)
# PURPOSE:     Register the SAM account-name cleanup fixture
# COPYRIGHT:   Copyright 2026 LiberNT

set(SAM_ACCOUNT_NAME_TEST ${CMAKE_CURRENT_BINARY_DIR}/account-name-keys.c)
set(SAM_DOMAIN_SOURCE ${REACTOS_HOST_SOURCE_ROOT}/dll/win32/samsrv/domain.c)
set(SAM_ACCOUNT_NAME_FIXTURE ${CMAKE_CURRENT_SOURCE_DIR}/account-name-keys.c.in)
set(SAM_ACCOUNT_NAME_GENERATOR ${CMAKE_CURRENT_SOURCE_DIR}/make-account-name-keys.cmake)
add_custom_command(OUTPUT ${SAM_ACCOUNT_NAME_TEST}
    COMMAND ${CMAKE_COMMAND} -DSOURCE=${SAM_DOMAIN_SOURCE} -DFIXTURE=${SAM_ACCOUNT_NAME_FIXTURE}
            -DOUTPUT=${SAM_ACCOUNT_NAME_TEST} -P ${SAM_ACCOUNT_NAME_GENERATOR}
    DEPENDS ${SAM_DOMAIN_SOURCE} ${SAM_ACCOUNT_NAME_FIXTURE} ${SAM_ACCOUNT_NAME_GENERATOR}
    VERBATIM)
add_executable(samsrv_account_name_keys ${SAM_ACCOUNT_NAME_TEST})
target_compile_features(samsrv_account_name_keys PRIVATE c_std_11)
add_test(NAME samsrv.account_name_keys COMMAND samsrv_account_name_keys)
