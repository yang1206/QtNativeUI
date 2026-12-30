# 启用测试
enable_testing()

# 查找Qt组件
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core Gui Widgets Test)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Gui Widgets Test)

# 设置Qt自动化工具
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# 简化的测试函数 - 不再需要src参数，直接使用name.cpp
function(add_qtnativeui_test name)
    add_executable(${name} ${name}.cpp)

    # 设置包含目录
    target_include_directories(${name} PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/../include
            ${CMAKE_CURRENT_SOURCE_DIR}/../src/private
    )

    # 链接库
    target_link_libraries(${name} PRIVATE
            Qt${QT_VERSION_MAJOR}::Core
            Qt${QT_VERSION_MAJOR}::Gui
            Qt${QT_VERSION_MAJOR}::Widgets
            Qt${QT_VERSION_MAJOR}::Test
            QtNativeUI::QtNativeUI
    )

    # 添加测试
    add_test(NAME ${name} COMMAND ${name})

    # 设置测试属性
    set_target_properties(${name} PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
    )

    # 设置测试超时
    set_tests_properties(${name} PROPERTIES
            TIMEOUT 60
    )
endfunction()

add_qtnativeui_test(tst_npicker)
add_qtnativeui_test(tst_npushbutton)
add_qtnativeui_test(tst_npickerdata)
add_qtnativeui_test(tst_nradiobutton)
add_qtnativeui_test(tst_ncalendardatepicker)
add_qtnativeui_test(tst_ndatepicker)
add_qtnativeui_test(tst_nlineedit)
add_qtnativeui_test(tst_nautosuggestbox)
add_qtnativeui_test(tst_ncombobox)
add_qtnativeui_test(tst_nslider)
add_qtnativeui_test(tst_nprogressbar)
add_qtnativeui_test(tst_nprogressring)
add_qtnativeui_test(tst_ninfobar)
add_qtnativeui_test(tst_npickerempty)
set_tests_properties(tst_npickerempty PROPERTIES TIMEOUT 10)
add_qtnativeui_test(tst_nmenu)
add_qtnativeui_test(tst_npickeranimation)
add_qtnativeui_test(tst_ntoolbutton)
add_qtnativeui_test(tst_niconsize)
add_qtnativeui_test(tst_ntableview)
add_qtnativeui_test(tst_nlistsections)
add_qtnativeui_test(tst_nlistview)
add_qtnativeui_test(tst_npivotbadge)
add_qtnativeui_test(tst_ntreeview)
add_qtnativeui_test(tst_ntabs)
add_qtnativeui_test(tst_npivot)
add_qtnativeui_test(tst_ntoggleswitch)
add_qtnativeui_test(tst_nnavigation)
add_qtnativeui_test(tst_noverlay)
add_qtnativeui_test(tst_nicon)
add_qtnativeui_test(tst_ntooltip)
add_qtnativeui_test(tst_nslideranimation)
add_qtnativeui_test(tst_nmainwindow)
target_link_libraries(tst_nmainwindow PRIVATE QWKWidgets)
add_qtnativeui_test(tst_nsuggestclear)
add_qtnativeui_test(tst_nrangeslideranimation)
add_qtnativeui_test(tst_ndialog)
target_link_libraries(tst_ndialog PRIVATE QWKWidgets)
add_qtnativeui_test(tst_nstackedstyle)
if(WIN32)
    target_link_libraries(tst_nmainwindow PRIVATE dwmapi)

    # QWindowKit caches the first managed window procedure, so run this scenario in its own process.
    if(QT_VERSION_MAJOR EQUAL 6)
        find_package(Qt6 QUIET COMPONENTS OpenGLWidgets)
        if(TARGET Qt6::OpenGLWidgets)
            add_qtnativeui_test(tst_ndialog_opengl)
            target_link_libraries(tst_ndialog_opengl PRIVATE Qt6::OpenGLWidgets)
        endif()
    endif()
endif()
add_qtnativeui_test(tst_nlistdrag)
