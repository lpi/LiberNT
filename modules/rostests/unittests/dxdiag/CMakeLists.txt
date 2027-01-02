
include_directories(
    ${LIBERNT_SOURCE_DIR}/modules/rostests/apitests/include
    ${LIBERNT_SOURCE_DIR}/base/applications/dxdiag
    ${LIBERNT_SOURCE_DIR}/sdk/lib/udmihelp)

list(APPEND SOURCE
    D3DClick.c
    DDLost.c
    D3DMark.c
    D3DStats.c
    DriverFiles.c
    DriverModel.c
    Report.c
    ${LIBERNT_SOURCE_DIR}/base/applications/dxdiag/d3dclick.c
    ${LIBERNT_SOURCE_DIR}/base/applications/dxdiag/ddlost.c
    ${LIBERNT_SOURCE_DIR}/base/applications/dxdiag/d3dhud.c
    ${LIBERNT_SOURCE_DIR}/base/applications/dxdiag/d3dmark.c
    ${LIBERNT_SOURCE_DIR}/base/applications/dxdiag/d3dstats.c
    ${LIBERNT_SOURCE_DIR}/base/applications/dxdiag/drvfiles.c
    ${LIBERNT_SOURCE_DIR}/base/applications/dxdiag/drvmodel.c
    ${LIBERNT_SOURCE_DIR}/base/applications/dxdiag/report.c
    testlist.c)

add_executable(dxdiag_unittest ${SOURCE})
target_link_libraries(dxdiag_unittest dxguid uuid)
set_module_type(dxdiag_unittest win32cui)
add_importlibs(dxdiag_unittest d3d11 dxgi gdi32 user32 comdlg32 shell32 ole32 oleaut32 setupapi msvcrt kernel32 ntdll)
add_rostests_file(TARGET dxdiag_unittest)
