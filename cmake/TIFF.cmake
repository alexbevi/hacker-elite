include(FetchContent)

function(hacker_elite_add_tiff)
    set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
    set(BUILD_SHARED_LIBS OFF)
    foreach(option IN ITEMS tiff-tools tiff-tests tiff-contrib tiff-docs tiff-install
            tiff-cxx tiff-opengl sphinx zlib libdeflate jpeg old-jpeg jpeg12 jbig lerc
            lzma zstd webp pixarlog ccitt thunder next logluv mdi extrasample-as-alpha)
        set(${option} OFF)
    endforeach()
    foreach(package IN ITEMS ZLIB Deflate JPEG TurboJPEG JBIG LERC liblzma ZSTD WebP OpenGL GLUT)
        set(CMAKE_DISABLE_FIND_PACKAGE_${package} TRUE)
    endforeach()
    set(tiff-static ON)
    set(lzw ON)
    set(packbits ON)
    FetchContent_Declare(libtiff
        URL https://download.osgeo.org/libtiff/tiff-4.7.2.tar.xz
        URL_HASH SHA256=4996f0c4f93094719b1ca5c6279b20e588773ba8a247533e486416fb662ddb88
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    FetchContent_MakeAvailable(libtiff)
    set(libtiff_SOURCE_DIR "${libtiff_SOURCE_DIR}" PARENT_SCOPE)
endfunction()

hacker_elite_add_tiff()
