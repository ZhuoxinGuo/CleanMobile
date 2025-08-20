cmake_minimum_required(VERSION 3.16)

project(clean-shell LANGUAGES C)

add_executable(clean-shell main.c
    src/desktop/lingdesktop.h
    src/desktop/lingdesktop.c
    src/desktop/lingappviewpage.h
    src/desktop/lingappviewpage.c
    src/desktop/lingappitem.h
    src/desktop/lingappitem.c
    src/desktop/lingappdrawer.h
    src/desktop/lingappdrawer.c
    src/ling/lingoperate.c
    src/ling/lingoperate.h
    src/ling/lingsysinfo.c
    src/ling/lingsysinfo.h
    src/statusbar/lingstatusbar.h
    src/statusbar/lingstatusbar.c
    src/statusbar/lingnotifycenter.h
    src/statusbar/lingnotifycenter.c
    src/statusbar/lingnotifyitem.c
    src/statusbar/lingnotifyitem.h
    src/statusbar/lingcontrolcenter.c
    src/statusbar/lingcontrolcenter.h
    src/ling/linggrid.h
    src/ling/linggrid.c
    src/ling/lingviewpager.h
    src/ling/lingviewpager.c
)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GTK4 REQUIRED gtk4)
pkg_check_modules(LIBNOTIFY REQUIRED libnotify)
pkg_check_modules(DBUS REQUIRED dbus-1)
include_directories(${GTK4_INCLUDE_DIRS})
link_directories(${GTK4_LIBRARY_DIRS})

pkg_check_modules(SDL3 REQUIRED sdl3)
include_directories(${SDL_INCLUDE_DIRS})
link_directories(${SDL_LIBRARY_DIRS})

# 查找FFmpeg库
find_package(PkgConfig)
pkg_search_module(LIBAVCODEC libavcodec)
pkg_search_module(LIBAVFORMAT libavformat)
pkg_search_module(LIBAVUTIL libavutil)
pkg_search_module(LIBSWSCALE libswscale)
pkg_search_module(LIBAVDEVICE libavdevice)

# 包含目录
include_directories(${LIBAVCODEC_INCLUDE_DIRS}
                    ${LIBAVFORMAT_INCLUDE_DIRS}
                    ${LIBAVUTIL_INCLUDE_DIRS}
                    ${LIBSWSCALE_INCLUDE_DIRS}
                    ${LIBAVDEVICE_INCLUDE_DIRS}
                    ${LIBNOTIFY_INCLUDE_DIRS}
                    ${DBUS_INCLUDE_DIRS})

# 链接库
link_directories(${LIBAVCODEC_LIBRARY_DIRS}
                 ${LIBAVFORMAT_LIBRARY_DIRS}
                 ${LIBAVUTIL_LIBRARY_DIRS}
                 ${LIBSWSCALE_LIBRARY_DIRS}
                 ${LIBAVDEVICE_LIBRARY_DIRS}
                 ${LIBNOTIFY_INCLUDE_DIRS}
                 ${DBUS_INCLUDE_DIRS})


target_include_directories(clean-shell PUBLIC ${GTK4_INCLUDE_DIRS})
target_link_libraries(clean-shell PUBLIC ${GTK4_LIBRARIES} ${SDL3_LIBRARIES}
${LIBAVCODEC_LIBRARIES} ${LIBAVFORMAT_LIBRARIES} ${LIBAVUTIL_LIBRARIES} ${LIBSWSCALE_LIBRARIES} ${LIBAVDEVICE_LIBRARIES}
${LIBNOTIFY_LIBRARIES}
    ${DBUS_LIBRARIES})

include_directories(./src/)
include_directories(./src/statusbar)
include_directories(./src/items)
include_directories(./src/desktop)
include_directories(./src/ling)

include_directories(./ui)

file(GLOB MY_RESOURCES "./ui/*.css")

include(GNUInstallDirs)
install(TARGETS clean-shell
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)




