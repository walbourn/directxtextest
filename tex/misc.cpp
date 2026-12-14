//-------------------------------------------------------------------------------------
// misc.cpp
//
// Copyright (c) Microsoft Corporation.
//-------------------------------------------------------------------------------------

#include <assert.h>

#include "directxtest.h"
#include "tex.h"

#include "DirectXTexP.h"
#include "scoped.h"

using namespace DirectX;

//-------------------------------------------------------------------------------------

extern HRESULT MD5Checksum(_In_ const ScratchImage& image, _Out_bytecap_x_(16) uint8_t *digest, size_t nimages = 0);
extern HRESULT SaveScratchImage( _In_z_ const wchar_t* szFile, _In_ DirectX::DDS_FLAGS flags, _In_ const ScratchImage& image );

//-------------------------------------------------------------------------------------

namespace
{
    inline bool IsEqual(float f1, float f2)
    {
        return (fabsf(f1 - f2) < 0.000001f) != 0;
    }
}


//-------------------------------------------------------------------------------------
// Test coverage for internal helpers
bool TEXTest::Test00()
{
    bool success = true;

    // scoped.h
    {
        auto fa = make_AlignedArrayFloat(2048);
        if (!fa)
        {
            printe( "ERROR: make_AlignedArrayFloat FAILED\n" );
            success = false;
        }

        fa = make_AlignedArrayFloat(0);
        if (!fa)
        {
            printe( "ERROR: make_AlignedArrayFloat zero FAILED\n" );
            success = false;
        }

        fa = make_AlignedArrayFloat(UINT32_MAX * 2);
        if (fa)
        {
            printe( "ERROR: make_AlignedArrayFloat too big FAILED\n" );
            success = false;
        }

        auto va = make_AlignedArrayXMVECTOR(2048);
        if (!va)
        {
            printe( "ERROR: make_AlignedArrayXMVECTOR FAILED\n" );
            success = false;
        }

        va = make_AlignedArrayXMVECTOR(0);
        if (!va)
        {
            printe( "ERROR: make_AlignedArrayXMVECTOR zero FAILED\n" );
            success = false;
        }

        va = make_AlignedArrayXMVECTOR(UINT32_MAX * 2);
        if (va)
        {
            printe( "ERROR: make_AlignedArrayXMVECTOR too big FAILED\n" );
            success = false;
        }

        {
            wchar_t tempPath[MAX_PATH] = {};
            if (!GetTempPathW(MAX_PATH, tempPath))
            {
                printe( "ERROR: GetTempPath FAILED (%08X)\n", static_cast<unsigned int>(HRESULT_FROM_WIN32(GetLastError())));
                return false;
            }

            wchar_t tempFile[MAX_PATH] = {};
            if (!GetTempFileNameW(tempPath, L"dxtex", 0, tempFile))
            {
                printe( "ERROR: GetTempFileNameW FAILED (%08X)\n", static_cast<unsigned int>(HRESULT_FROM_WIN32(GetLastError())));
                return false;
            }

            HANDLE hFile = CreateFile2(
                tempFile,
                GENERIC_WRITE | DELETE, 0, CREATE_ALWAYS,
                nullptr);
            if (!hFile)
            {
                printe( "ERROR: CrateFile FAILED (%08X)\n%S\n", static_cast<unsigned int>(HRESULT_FROM_WIN32(GetLastError())), tempFile);
                return false;
            }

            {
                auto_delete_file delonfail(hFile);
                // Let this get destructed with the handle active.
            }

            if (!CloseHandle(hFile))
            {
                printe( "ERROR: CloseHandle FAILED (%08X)\n", static_cast<unsigned int>(HRESULT_FROM_WIN32(GetLastError())));
                return false;
            }

            if (GetFileAttributesW(tempFile) != INVALID_FILE_ATTRIBUTES)
            {
                printe( "ERROR: auto_delete_file failed\n");
                success = false;
            }
        }

        // TODO: ScopedHandle
        // TODO: ScopedFindHandle
    }

    // TODO: Internal::DetermineImageArray invalid args
    // TODO: Internal::SetupImageArray invalid args

    return success;
}


//-------------------------------------------------------------------------------------
// CopyRectangle
bool TEXTest::Test09()
{
    bool success = true;

    // Test image
    wchar_t szPath[MAX_PATH] = {};
    DWORD ret = ExpandEnvironmentStringsW(MEDIA_PATH L"test8888.dds", szPath, MAX_PATH);
    if ( !ret || ret > MAX_PATH )
    {
        printe( "ERROR: ExpandEnvironmentStrings FAILED\n" );
        return false;
    }

#if defined(_DEBUG) && defined(VERBOSE)
    OutputDebugString(szPath);
    OutputDebugStringA("\n");
#endif

    // Form dest path
    wchar_t ext[_MAX_EXT];
    wchar_t fname[_MAX_FNAME];
    _wsplitpath_s( szPath, nullptr, 0, nullptr, 0, fname, _MAX_FNAME, ext, _MAX_EXT );

    wchar_t tempDir[MAX_PATH] = {};
    ret = ExpandEnvironmentStringsW(TEMP_PATH L"cpy", tempDir, MAX_PATH);
    if ( !ret || ret > MAX_PATH )
    {
        printe( "ERROR: ExpandEnvironmentStrings FAILED\n" );
        return false;
    }

    CreateDirectoryW( tempDir, nullptr );

    const TexMetadata checkTest = { 32, 32, 1, 1, 1, 0, 0, DXGI_FORMAT_R8G8B8A8_UNORM, TEX_DIMENSION_TEXTURE2D };

    TexMetadata metadata;
    ScratchImage imageTest;
    HRESULT hr = LoadFromDDSFile( szPath, DDS_FLAGS_FORCE_RGB, &metadata, imageTest );
    if ( FAILED(hr) )
    {
        printe( "Failed loading dds (HRESULT %08X):\n%ls\n", static_cast<unsigned int>(hr), szPath );
        return false;
    }
    else if ( memcmp( &metadata, &checkTest, sizeof(TexMetadata) ) != 0 )
    {
        printe( "Metadata error in DDS:\n%ls\n", szPath );
        printmeta( &metadata );
        printmetachk( &checkTest );
        return false;
    }

    // Windows Logo
    ret = ExpandEnvironmentStringsW(MEDIA_PATH L"windowslogo_X8R8G8B8.dds", szPath, MAX_PATH);
    if ( !ret || ret > MAX_PATH )
    {
        printe( "ERROR: ExpandEnvironmentStrings FAILED\n" );
        return false;
    }

#if defined(_DEBUG) && defined(VERBOSE)
    OutputDebugString(szPath);
    OutputDebugStringA("\n");
#endif

    const TexMetadata checkLogo = { 256, 256, 1, 1, 1, 0, TEX_ALPHA_MODE_OPAQUE, DXGI_FORMAT_R8G8B8A8_UNORM, TEX_DIMENSION_TEXTURE2D };

    ScratchImage imageLogo;
    hr = LoadFromDDSFile( szPath, DDS_FLAGS_FORCE_RGB, &metadata, imageLogo );
    if ( FAILED(hr) )
    {
        printe( "Failed loading dds (HRESULT %08X):\n%ls\n", static_cast<unsigned int>(hr), szPath );
        return false;
    }
    else if ( memcmp( &metadata, &checkLogo, sizeof(TexMetadata) ) != 0 )
    {
        printe( "Metadata error in DDS:\n%ls\n", szPath );
        printmeta( &metadata );
        printmetachk( &checkLogo );
        return false;
    }

#ifndef BUILD_BVT_ONLY
    // Earth
    ret = ExpandEnvironmentStringsW(MEDIA_PATH L"earth_A2B10G10R10.dds", szPath, MAX_PATH);
    if ( !ret || ret > MAX_PATH )
    {
        printe( "ERROR: ExpandEnvironmentStrings FAILED\n" );
        return false;
    }

#if defined(_DEBUG) && defined(VERBOSE)
    OutputDebugString(szPath);
    OutputDebugStringA("\n");
#endif

    const TexMetadata checkEarth = { 512, 256, 1, 1, 10, 0, 0, DXGI_FORMAT_R10G10B10A2_UNORM, TEX_DIMENSION_TEXTURE2D };

    ScratchImage imageEarth;
    hr = LoadFromDDSFile( szPath, DDS_FLAGS_NONE, &metadata, imageEarth );
    if ( FAILED(hr) )
    {
        printe( "Failed loading dds (HRESULT %08X):\n%ls\n", static_cast<unsigned int>(hr), szPath );
        return false;
    }
    else if ( memcmp( &metadata, &checkEarth, sizeof(TexMetadata) ) != 0 )
    {
        printe( "Metadata error in DDS:\n%ls\n", szPath );
        printmeta( &metadata );
        printmetachk( &checkEarth );
        return false;
    }
#endif // !BUILD_BVT_ONLY

    // Copy (same format)
    assert( imageLogo.GetMetadata().format == imageTest.GetMetadata().format );
    for( UINT x=0; x < 16; ++x )
    {
        for( UINT y=0; y < 16; ++y )
        {
            ScratchImage image;
            hr = image.InitializeFromImage( *imageLogo.GetImage(0,0,0) );
            if ( FAILED(hr) )
            {
                success = false;
                printe( "Failed making copy of logo image (HRESULT %08X)\n", static_cast<unsigned int>(hr) );
            }
            else
            {
                Rect rct = { 0, 0, 32, 32 };
                hr = CopyRectangle( *imageTest.GetImage(0,0,0), rct, *image.GetImage(0,0,0), TEX_FILTER_DEFAULT, x, y );
                if (FAILED(hr))
                {
                    success = false;
                    printe( "Failed doing test->logo offset %u by %u (HRESULT %08X)\n", x, y, static_cast<unsigned int>(hr) );
                }
                else
                {
                    // TODO - Verify the image data (perhaps MD5 checksum)

                    wchar_t tname[MAX_PATH] = {};
                    swprintf_s( tname, L"%s_%u_%u", fname, x, y );

                    wchar_t szDestPath[MAX_PATH] = {};
                    _wmakepath_s( szDestPath, MAX_PATH, nullptr, tempDir, tname, L".dds" );

                    SaveScratchImage( szDestPath, DDS_FLAGS_NONE, image );
                }
            }
        }
    }

    // Copy (same format with source offset)
    for( size_t x=0; x < 16; ++x )
    {
        for( size_t y=0; y < 16; ++y )
        {
            ScratchImage image;
            hr = image.InitializeFromImage( *imageLogo.GetImage(0,0,0) );
            if ( FAILED(hr) )
            {
                success = false;
                printe( "Failed making copy of logo image (HRESULT %08X)\n", static_cast<unsigned int>(hr) );
            }
            else
            {
                Rect rct = { 5, 10, 25, 20 };
                hr = CopyRectangle( *imageTest.GetImage(0,0,0), rct, *image.GetImage(0,0,0), TEX_FILTER_DEFAULT, x, y );
                if (FAILED(hr))
                {
                    success = false;
                    printe( "Failed doing test->logo (%zu,%zu,%zu,%zu) offset %zu by %zu (HRESULT %08X)\n",
                            rct.x, rct.y, rct.w, rct.h, x, y, static_cast<unsigned int>(hr) );
                }
                else
                {
                    // TODO - Verify the image data (perhaps MD5 checksum)

                    wchar_t tname[MAX_PATH] = {};
                    swprintf_s( tname, L"offset_%s_%zu_%zu", fname, x, y );

                    wchar_t szDestPath[MAX_PATH] = {};
                    _wmakepath_s( szDestPath, MAX_PATH, nullptr, tempDir, tname, L".dds" );

                    SaveScratchImage( szDestPath, DDS_FLAGS_NONE, image );
                }
            }
        }
    }

#ifndef BUILD_BVT_ONLY
    // Copy (with conversion)
    assert( imageLogo.GetMetadata().format != imageEarth.GetMetadata().format );
    for( size_t x=0; x < 16; ++x )
    {
        for( size_t y=0; y < 16; ++y )
        {
            ScratchImage image;
            hr = image.InitializeFromImage( *imageEarth.GetImage(0,0,0) );
            if ( FAILED(hr) )
            {
                success = false;
                printe( "Failed making copy of earth image (HRESULT %08X)\n", static_cast<unsigned int>(hr) );
            }
            else
            {
                Rect rct = { 0, 0, 200, 200 };
                hr = CopyRectangle( *imageLogo.GetImage(0,0,0), rct, *image.GetImage(0,0,0), TEX_FILTER_DEFAULT, x, y );
                if (FAILED(hr))
                {
                    success = false;
                    printe( "Failed doing logo->earth offset %zu by %zu (HRESULT %08X)\n", x, y, static_cast<unsigned int>(hr) );
                }
                else
                {
                    // TODO - Verify the image data (perhaps MD5 checksum)

                    wchar_t tname[MAX_PATH] = {};
                    swprintf_s( tname, L"cvt_%s_%zu_%zu", fname, x, y );

                    wchar_t szDestPath[MAX_PATH] = {};
                    _wmakepath_s( szDestPath, MAX_PATH, nullptr, tempDir, tname, L".dds" );

                    SaveScratchImage( szDestPath, DDS_FLAGS_NONE, image );
                }
            }
        }
    }

    // Copy (with conversion with source offset)
    for( size_t x=0; x < 16; ++x )
    {
        for( size_t y=0; y < 16; ++y )
        {
            ScratchImage image;
            hr = image.InitializeFromImage( *imageEarth.GetImage(0,0,0) );
            if ( FAILED(hr) )
            {
                success = false;
                printe( "Failed making copy of earth image (HRESULT %08X)\n", static_cast<unsigned int>(hr) );
            }
            else
            {
                Rect rct = { 100, 50, 128, 64 };
                hr = CopyRectangle( *imageLogo.GetImage(0,0,0), rct, *image.GetImage(0,0,0), TEX_FILTER_DEFAULT, x, y );
                if (FAILED(hr))
                {
                    success = false;
                    printe( "Failed doing logo->earth (%zu,%zu,%zu,%zu) offset %zu by %zu (HRESULT %08X)\n",
                            rct.x, rct.y, rct.w, rct.h, x, y, static_cast<unsigned int>(hr) );
                }
                else
                {
                    // TODO - Verify the image data (perhaps MD5 checksum)

                    wchar_t tname[MAX_PATH] = {};
                    swprintf_s( tname, L"cvt_offset_%s_%zu_%zu", fname, x, y );

                    wchar_t szDestPath[MAX_PATH] = {};
                    _wmakepath_s( szDestPath, MAX_PATH, nullptr, tempDir, tname, L".dds" );

                    SaveScratchImage( szDestPath, DDS_FLAGS_NONE, image );
                }
            }
        }
    }
#endif // !BUILD_BVT_ONLY

    // Copy compressed blocks from DDS files, including the small mip levels.
    {
        const struct
        {
            TexMetadata metadata;
            const wchar_t* fname;
        } files[] =
        {
            { { 32, 32, 1, 1, 1, 0, 0, DXGI_FORMAT_BC1_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"testdxt1.dds" },
#ifndef BUILD_BVT_ONLY
            { { 256, 256, 1, 1, 1, 0, 0, DXGI_FORMAT_BC2_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"windowslogo_DXT3.dds" },
            { { 256, 256, 1, 1, 9, 0, 0, DXGI_FORMAT_BC6H_SF16, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"bc6h_sf16.dds" },
            { { 256, 256, 1, 1, 9, 0, 0, DXGI_FORMAT_BC7_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"bc7_unorm.dds" },
#endif
        };

        for (const auto& file : files)
        {
            ret = ExpandEnvironmentStringsW(file.fname, szPath, MAX_PATH);
            if (!ret || ret > MAX_PATH)
            {
                printe("ERROR: ExpandEnvironmentStrings FAILED\n");
                return false;
            }

            ScratchImage source;
            hr = LoadFromDDSFile(szPath, DDS_FLAGS_NONE, &metadata, source);
            if (FAILED(hr))
            {
                success = false;
                printe("Failed loading BC dds (%08X):\n%ls\n", static_cast<unsigned int>(hr), szPath);
                continue;
            }
            if (memcmp(&metadata, &file.metadata, sizeof(TexMetadata)) != 0)
            {
                success = false;
                printe("Metadata error in BC DDS:\n%ls\n", szPath);
                printmeta(&metadata);
                printmetachk(&file.metadata);
                continue;
            }

            for (size_t mip = 0; mip < metadata.mipLevels; ++mip)
            {
                const Image* src = source.GetImage(mip, 0, 0);
                const size_t bytesPerBlock = metadata.format == DXGI_FORMAT_BC1_UNORM ? 8 : 16;
                const struct
                {
                    Rect rect;
                    size_t xOffset, yOffset;
                    size_t srcBlockX, srcBlockY, dstBlockX, dstBlockY, blockWidth, blockHeight;
                } copies[] =
                {
                    { { 0, 0, src->width, src->height }, 0, 0,
                        0, 0, 0, 0, (src->width + 3) / 4, (src->height + 3) / 4 },
                    { { 4, 4, 8, 8 }, 12, 8, 1, 1, 3, 2, 2, 2 },
                    { { 5, 6, 6, 5 }, 9, 5, 1, 1, 2, 1, 2, 2 },
                };
                const size_t copyCount = (src->width >= 32 && src->height >= 32) ? std::size(copies) : 1;
                for (size_t index = 0; index < copyCount; ++index)
                {
                    const auto& copy = copies[index];
                    ScratchImage image;
                    hr = image.Initialize2D(src->format, src->width, src->height, 1, 1);
                    if (FAILED(hr))
                    {
                        success = false;
                        printe("Failed initializing BC destination (%08X):\n%ls\n",
                            static_cast<unsigned int>(hr), szPath);
                        continue;
                    }

                    const Image* dst = image.GetImage(0, 0, 0);
                    memset(dst->pixels, 0xcd, dst->slicePitch);
                    hr = CopyRectangle(*src, copy.rect, *dst, TEX_FILTER_DEFAULT, copy.xOffset, copy.yOffset);
                    if (FAILED(hr))
                    {
                        success = false;
                        printe("Failed BC file copy mip %zu case %zu (%08X):\n%ls\n",
                            mip, index, static_cast<unsigned int>(hr), szPath);
                        continue;
                    }

                    bool match = true;
                    const uint8_t untouched[16] =
                    {
                        0xcd, 0xcd, 0xcd, 0xcd, 0xcd, 0xcd, 0xcd, 0xcd,
                        0xcd, 0xcd, 0xcd, 0xcd, 0xcd, 0xcd, 0xcd, 0xcd,
                    };
                    for (size_t y = 0; y < (dst->height + 3) / 4; ++y)
                    {
                        for (size_t x = 0; x < (dst->width + 3) / 4; ++x)
                        {
                            const uint8_t* expected = untouched;
                            if (x >= copy.dstBlockX && x < copy.dstBlockX + copy.blockWidth
                                && y >= copy.dstBlockY && y < copy.dstBlockY + copy.blockHeight)
                            {
                                expected = src->pixels + (copy.srcBlockY + y - copy.dstBlockY) * src->rowPitch
                                    + (copy.srcBlockX + x - copy.dstBlockX) * bytesPerBlock;
                            }
                            if (memcmp(dst->pixels + y * dst->rowPitch + x * bytesPerBlock, expected, bytesPerBlock) != 0)
                            {
                                match = false;
                            }
                        }
                    }
                    if (!match)
                    {
                        success = false;
                        printe("BC file copy data mismatch mip %zu case %zu:\n%ls\n", mip, index, szPath);
                    }
                }
            }
        }
    }

    // Copy compressed blocks without conversion (synthetic data also works in BVT mode).
    {
        const struct
        {
            DXGI_FORMAT format;
            size_t bytesPerBlock;
        } formats[] =
        {
            { DXGI_FORMAT_BC1_TYPELESS, 8 },
            { DXGI_FORMAT_BC1_UNORM, 8 },
            { DXGI_FORMAT_BC1_UNORM_SRGB, 8 },
            { DXGI_FORMAT_BC2_TYPELESS, 16 },
            { DXGI_FORMAT_BC2_UNORM, 16 },
            { DXGI_FORMAT_BC2_UNORM_SRGB, 16 },
            { DXGI_FORMAT_BC3_TYPELESS, 16 },
            { DXGI_FORMAT_BC3_UNORM, 16 },
            { DXGI_FORMAT_BC3_UNORM_SRGB, 16 },
            { DXGI_FORMAT_BC4_TYPELESS, 8 },
            { DXGI_FORMAT_BC4_UNORM, 8 },
            { DXGI_FORMAT_BC4_SNORM, 8 },
            { DXGI_FORMAT_BC5_TYPELESS, 16 },
            { DXGI_FORMAT_BC5_UNORM, 16 },
            { DXGI_FORMAT_BC5_SNORM, 16 },
            { DXGI_FORMAT_BC6H_TYPELESS, 16 },
            { DXGI_FORMAT_BC6H_UF16, 16 },
            { DXGI_FORMAT_BC6H_SF16, 16 },
            { DXGI_FORMAT_BC7_TYPELESS, 16 },
            { DXGI_FORMAT_BC7_UNORM, 16 },
            { DXGI_FORMAT_BC7_UNORM_SRGB, 16 },
        };

        const struct
        {
            const char* name;
            size_t srcWidth, srcHeight, dstWidth, dstHeight;
            Rect rect;
            size_t xOffset, yOffset;
            size_t srcBlockX, srcBlockY, dstBlockX, dstBlockY, blockWidth, blockHeight;
        } copies[] =
        {
            { "full image", 20, 16, 24, 20, { 0, 0, 20, 16 }, 0, 0, 0, 0, 0, 0, 5, 4 },
            { "aligned offsets", 20, 16, 24, 20, { 4, 4, 8, 8 }, 12, 8, 1, 1, 3, 2, 2, 2 },
            { "unaligned offsets", 20, 16, 24, 20, { 5, 6, 6, 5 }, 9, 5, 1, 1, 2, 1, 2, 2 },
            { "single pixel", 20, 16, 24, 20, { 6, 5, 1, 1 }, 3, 2, 1, 1, 0, 0, 1, 1 },
            { "last block", 20, 16, 24, 20, { 16, 12, 4, 4 }, 20, 16, 4, 3, 5, 4, 1, 1 },
            { "partial edge block", 7, 5, 11, 9, { 4, 4, 3, 1 }, 8, 8, 1, 1, 2, 2, 1, 1 },
            { "non-multiple of four", 7, 5, 11, 9, { 0, 0, 7, 5 }, 4, 4, 0, 0, 1, 1, 2, 2 },
            { "1x1 mip", 1, 1, 1, 1, { 0, 0, 1, 1 }, 0, 0, 0, 0, 0, 0, 1, 1 },
            { "2x3 mip", 2, 3, 2, 3, { 0, 0, 2, 3 }, 0, 0, 0, 0, 0, 0, 1, 1 },
            { "3x2 mip", 3, 2, 3, 2, { 0, 0, 3, 2 }, 0, 0, 0, 0, 0, 0, 1, 1 },
        };

        uint8_t srcPixels[1024];
        uint8_t dstPixels[1024];
        uint8_t expected[1024];
        for (size_t i = 0; i < sizeof(srcPixels); ++i)
        {
            srcPixels[i] = static_cast<uint8_t>((i * 37 + i / 7) % 251);
        }

        for (const auto& fmt : formats)
        {
            for (const auto& copy : copies)
            {
                for (size_t padded = 0; padded < 2; ++padded)
                {
                    const size_t srcRowBytes = ((copy.srcWidth + 3) / 4) * fmt.bytesPerBlock;
                    const size_t dstRowBytes = ((copy.dstWidth + 3) / 4) * fmt.bytesPerBlock;
                    const size_t srcPitch = srcRowBytes + padded * 13;
                    const size_t dstPitch = dstRowBytes + padded * 29;
                    const Image src = { copy.srcWidth, copy.srcHeight, fmt.format, srcPitch,
                        ((copy.srcHeight - 1) / 4) * srcPitch + srcRowBytes, srcPixels };
                    const Image dst = { copy.dstWidth, copy.dstHeight, fmt.format, dstPitch,
                        ((copy.dstHeight - 1) / 4) * dstPitch + dstRowBytes, dstPixels };

                    memset(dstPixels, 0xcd, sizeof(dstPixels));
                    memset(expected, 0xcd, sizeof(expected));
                    for (size_t y = 0; y < copy.blockHeight; ++y)
                    {
                        for (size_t x = 0; x < copy.blockWidth; ++x)
                        {
                            memcpy(expected + (copy.dstBlockY + y) * dstPitch + (copy.dstBlockX + x) * fmt.bytesPerBlock,
                                srcPixels + (copy.srcBlockY + y) * srcPitch + (copy.srcBlockX + x) * fmt.bytesPerBlock,
                                fmt.bytesPerBlock);
                        }
                    }

                    hr = CopyRectangle(src, copy.rect, dst, TEX_FILTER_DEFAULT, copy.xOffset, copy.yOffset);
                    if (hr != S_OK)
                    {
                        success = false;
                        printe("Failed BC copy %s format %u padded %zu (%08X)\n",
                            copy.name, static_cast<unsigned int>(fmt.format), padded, static_cast<unsigned int>(hr));
                    }
                    else if (memcmp(dstPixels, expected, sizeof(dstPixels)) != 0)
                    {
                        success = false;
                        printe("BC copy data mismatch %s format %u padded %zu\n",
                            copy.name, static_cast<unsigned int>(fmt.format), padded);
                    }
                }
            }

            const Image src = { 20, 16, fmt.format, 5 * fmt.bytesPerBlock, 20 * fmt.bytesPerBlock, srcPixels };
            const Image dst = { 24, 20, fmt.format, 6 * fmt.bytesPerBlock, 30 * fmt.bytesPerBlock, dstPixels };
            const Rect rect = { 4, 4, 8, 8 };
            const auto checkFailure = [&](const char* name, const Image& source, const Rect& rct,
                const Image& dest, size_t x, size_t y, HRESULT expectedHR)
            {
                memset(dstPixels, 0xcd, sizeof(dstPixels));
                memset(expected, 0xcd, sizeof(expected));
                const HRESULT result = CopyRectangle(source, rct, dest, TEX_FILTER_DEFAULT, x, y);
                if (result != expectedHR)
                {
                    success = false;
                    printe("Failed BC copy %s format %u (%08X, expected %08X)\n", name,
                        static_cast<unsigned int>(fmt.format), static_cast<unsigned int>(result),
                        static_cast<unsigned int>(expectedHR));
                }
                if (memcmp(dstPixels, expected, sizeof(dstPixels)) != 0)
                {
                    success = false;
                    printe("BC copy %s modified destination on failure, format %u\n",
                        name, static_cast<unsigned int>(fmt.format));
                }
            };

            const struct
            {
                const char* name;
                Rect rect;
                size_t xOffset, yOffset;
            } invalidRects[] =
            {
                { "zero width", { 0, 0, 0, 4 }, 0, 0 },
                { "zero height", { 0, 0, 4, 0 }, 0, 0 },
                { "source x", { 20, 0, 4, 4 }, 0, 0 },
                { "source y", { 0, 16, 4, 4 }, 0, 0 },
                { "source right", { 16, 0, 5, 4 }, 0, 0 },
                { "source bottom", { 0, 12, 4, 5 }, 0, 0 },
                { "destination x", { 0, 0, 4, 4 }, 24, 0 },
                { "destination y", { 0, 0, 4, 4 }, 0, 20 },
                { "destination right", { 0, 0, 8, 4 }, 20, 0 },
                { "destination bottom", { 0, 0, 4, 8 }, 0, 16 },
                { "block footprint right", { 1, 0, 4, 4 }, 20, 0 },
                { "block footprint bottom", { 0, 1, 4, 4 }, 0, 16 },
                { "source x overflow", { SIZE_MAX, 0, 4, 4 }, 0, 0 },
                { "source y overflow", { 0, SIZE_MAX, 4, 4 }, 0, 0 },
                { "source width overflow", { 4, 0, SIZE_MAX, 4 }, 0, 0 },
                { "source height overflow", { 0, 4, 4, SIZE_MAX }, 0, 0 },
                { "destination x overflow", { 0, 0, 4, 4 }, SIZE_MAX, 0 },
                { "destination y overflow", { 0, 0, 4, 4 }, 0, SIZE_MAX },
            };
            for (const auto& invalid : invalidRects)
            {
                checkFailure(invalid.name, src, invalid.rect, dst, invalid.xOffset, invalid.yOffset, E_INVALIDARG);
            }

            auto img = src;
            img.pixels = nullptr;
            checkFailure("null source", img, rect, dst, 0, 0, E_POINTER);
            img = dst;
            img.pixels = nullptr;
            checkFailure("null destination", src, rect, img, 0, 0, E_POINTER);

            const DXGI_FORMAT otherFormats[] =
            {
                fmt.format == DXGI_FORMAT_BC1_UNORM ? DXGI_FORMAT_BC4_UNORM : DXGI_FORMAT_BC1_UNORM,
                fmt.format == DXGI_FORMAT_BC7_UNORM ? DXGI_FORMAT_BC3_UNORM : DXGI_FORMAT_BC7_UNORM,
                DXGI_FORMAT_R8G8B8A8_UNORM,
            };
            for (const auto other : otherFormats)
            {
                img = dst;
                img.format = other;
                checkFailure("format conversion", src, rect, img, 0, 0, HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED));
                img = src;
                img.format = other;
                checkFailure("reverse format conversion", img, rect, dst, 0, 0, HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED));
            }

            for (size_t i = 0; i < 4; ++i)
            {
                auto badSrc = src;
                auto badDst = dst;
                switch (i)
                {
                case 0:
                    badSrc.rowPitch = badDst.rowPitch = 0;
                    break;
                case 1:
                    --badSrc.rowPitch;
                    --badDst.rowPitch;
                    break;
                case 2:
                    badSrc.slicePitch = badDst.slicePitch = 0;
                    break;
                case 3:
                    badSrc.slicePitch = 2 * src.rowPitch + 3 * fmt.bytesPerBlock - 1;
                    badDst.slicePitch = dst.rowPitch + 2 * fmt.bytesPerBlock - 1;
                    break;
                }
                checkFailure("source storage", badSrc, rect, dst, 0, 0, E_FAIL);
                checkFailure("destination storage", src, rect, badDst, 0, 0, E_FAIL);
            }
        }
    }

    // invalid args
    {
        Image nullin = {};
        nullin.width = nullin.height = 256;
        nullin.format = DXGI_FORMAT_R8G8B8A8_UNORM;
        Rect rct = { 2, 2, 8, 8 };

        Image nullout = {};
        nullout.width = nullout.height = 256;
        nullout.format = DXGI_FORMAT_R8G8B8A8_UNORM;
        hr = CopyRectangle(nullin, rct, nullout, TEX_FILTER_DEFAULT, 0, 0);
        if (hr != E_POINTER)
        {
            success = false;
            printe("Failed invalid arg src test (%08X)\n", static_cast<unsigned int>(hr));
        }

        hr = CopyRectangle(*imageTest.GetImage(0, 0, 0), rct, nullout, TEX_FILTER_DEFAULT, 0, 0);
        if (hr != E_POINTER)
        {
            success = false;
            printe("Failed invalid arg dest test (%08X)\n", static_cast<unsigned int>(hr));
        }

        ScratchImage image;
        hr = image.InitializeFromImage( *imageTest.GetImage(0,0,0) );
        if ( FAILED(hr) )
        {
            success = false;
            printe( "Failed making copy of earth image (HRESULT %08X)\n", static_cast<unsigned int>(hr) );
        }
        else
        {
            hr = CopyRectangle(*imageTest.GetImage(0, 0, 0), rct, *image.GetImage(0, 0, 0), TEX_FILTER_DEFAULT, INT32_MAX, INT32_MAX);
            if (hr != E_INVALIDARG)
            {
                success = false;
                printe("Failed invalid arg offset test (%08X)\n", static_cast<unsigned int>(hr));
            }

            Rect rct2 = {};
            hr = CopyRectangle(*imageTest.GetImage(0, 0, 0), rct2, *image.GetImage(0, 0, 0), TEX_FILTER_DEFAULT, 0, 0);
            if (hr != E_INVALIDARG)
            {
                success = false;
                printe("Failed invalid arg rect test (%08X)\n", static_cast<unsigned int>(hr));
            }

            auto img = *imageTest.GetImage(0, 0, 0);
            img.pixels = nullptr;
            hr = CopyRectangle(img, rct, *image.GetImage(0, 0, 0), TEX_FILTER_DEFAULT, 0, 0);
            if (hr != E_POINTER)
            {
                success = false;
                printe("Failed invalid src image test (%08X)\n", static_cast<unsigned int>(hr));
            }

            img = *image.GetImage(0, 0, 0);
            img.pixels = nullptr;
            hr = CopyRectangle(*imageTest.GetImage(0, 0, 0), rct, img, TEX_FILTER_DEFAULT, 0, 0);
            if (hr != E_POINTER)
            {
                success = false;
                printe("Failed invalid dest image test (%08X)\n", static_cast<unsigned int>(hr));
            }

            img = *imageTest.GetImage(0, 0, 0);
            img.format = DXGI_FORMAT_UNKNOWN;
            hr = CopyRectangle(img, rct, *image.GetImage(0, 0, 0), TEX_FILTER_DEFAULT, 0, 0);
            if (hr != E_INVALIDARG)
            {
                success = false;
                printe("Failed invalid src format test (%08X)\n", static_cast<unsigned int>(hr));
            }

            img = *image.GetImage(0, 0, 0);
            img.format = DXGI_FORMAT_UNKNOWN;
            hr = CopyRectangle(*imageTest.GetImage(0, 0, 0), rct, img, TEX_FILTER_DEFAULT, 0, 0);
            if (hr != E_INVALIDARG)
            {
                success = false;
                printe("Failed invalid dest format test (%08X)\n", static_cast<unsigned int>(hr));
            }

            img = *imageTest.GetImage(0, 0, 0);
            img.format = DXGI_FORMAT_P8;
            hr = CopyRectangle(img, rct, *image.GetImage(0, 0, 0), TEX_FILTER_DEFAULT, 0, 0);
            if (hr != HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED))
            {
                success = false;
                printe("Failed unsupported src format test (%08X)\n", static_cast<unsigned int>(hr));
            }

            img = *image.GetImage(0, 0, 0);
            img.format = DXGI_FORMAT_P8;
            hr = CopyRectangle(*imageTest.GetImage(0, 0, 0), rct, img, TEX_FILTER_DEFAULT, 0, 0);
            if (hr != HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED))
            {
                success = false;
                printe("Failed unsupported dest format test (%08X)\n", static_cast<unsigned int>(hr));
            }

            img = *imageTest.GetImage(0, 0, 0);
            img.format = DXGI_FORMAT_R1_UNORM;
            hr = CopyRectangle(img, rct, *image.GetImage(0, 0, 0), TEX_FILTER_DEFAULT, 0, 0);
            if (hr != HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED))
            {
                success = false;
                printe("Failed mono src format test (%08X)\n", static_cast<unsigned int>(hr));
            }

            img = *image.GetImage(0, 0, 0);
            img.format = DXGI_FORMAT_R1_UNORM;
            hr = CopyRectangle(*imageTest.GetImage(0, 0, 0), rct, img, TEX_FILTER_DEFAULT, 0, 0);
            if (hr != HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED))
            {
                success = false;
                printe("Failed mono dest format test (%08X)\n", static_cast<unsigned int>(hr));
            }
        }
    }

    return success;
}


//-------------------------------------------------------------------------------------
// ComputeMSE
bool TEXTest::Test10()
{
    bool success = true;

    // Load source images (must be same size)

    // Windows Logo
    wchar_t szPath[MAX_PATH] = {};
    DWORD ret = ExpandEnvironmentStringsW(MEDIA_PATH L"windowslogo_X8R8G8B8.dds", szPath, MAX_PATH);
    if ( !ret || ret > MAX_PATH )
    {
        printe( "ERROR: ExpandEnvironmentStrings FAILED\n" );
        return false;
    }

#if defined(_DEBUG) && defined(VERBOSE)
    OutputDebugString(szPath);
    OutputDebugStringA("\n");
#endif

    ScratchImage imageLogo;
    HRESULT hr = LoadFromDDSFile( szPath, DDS_FLAGS_NONE, nullptr, imageLogo );
    if ( FAILED(hr) )
    {
        printe( "Failed loading dds (HRESULT %08X):\n%ls\n", static_cast<unsigned int>(hr), szPath );
        return false;
    }

    // First MSE
    float mse, mseV[4];
    hr = ComputeMSE( *imageLogo.GetImage(0,0,0), *imageLogo.GetImage(0,0,0), mse, mseV );
    if ( FAILED(hr) )
    {
        success = false;
        printe( "Failed computing first MSE (HRESULT %08X):\n", static_cast<unsigned int>(hr) );
    }
    else if ( !IsEqual( mse, 0.f ) )
    {
        success = false;
        printe( "MSE = %f (%f %f %f %f)... 0.f\n", mse, mseV[0], mseV[1], mseV[2], mseV[3] );
    }

#ifndef BUILD_BVT_ONLY
    // Windows 95 Logo
    ret = ExpandEnvironmentStringsW(MEDIA_PATH L"win95.dds", szPath, MAX_PATH);
    if ( !ret || ret > MAX_PATH )
    {
        printe( "ERROR: ExpandEnvironmentStrings FAILED\n" );
        return false;
    }

#if defined(_DEBUG) && defined(VERBOSE)
    OutputDebugString(szPath);
    OutputDebugStringA("\n");
#endif

    ScratchImage imageWin95;
    hr = LoadFromDDSFile( szPath, DDS_FLAGS_NONE, nullptr, imageWin95 );
    if ( FAILED(hr) )
    {
        printe( "Failed loading dds (HRESULT %08X):\n%ls\n", static_cast<unsigned int>(hr), szPath );
        return false;
    }

    // DX logo
    ret = ExpandEnvironmentStringsW(MEDIA_PATH L"dx5_logo.dds", szPath, MAX_PATH);
    if ( !ret || ret > MAX_PATH )
    {
        printe( "ERROR: ExpandEnvironmentStrings FAILED\n" );
        return false;
    }

#if defined(_DEBUG) && defined(VERBOSE)
    OutputDebugString(szPath);
    OutputDebugStringA("\n");
#endif

    ScratchImage imageDX;
    hr = LoadFromDDSFile( szPath, DDS_FLAGS_NONE, nullptr, imageDX );
    if ( FAILED(hr) )
    {
        printe( "Failed loading dds (HRESULT %08X):\n%ls\n", static_cast<unsigned int>(hr), szPath );
        return false;
    }

    // Alpha Edge
    ret = ExpandEnvironmentStringsW(MEDIA_PATH L"alphaedge.dds", szPath, MAX_PATH);
    if ( !ret || ret > MAX_PATH )
    {
        printe( "ERROR: ExpandEnvironmentStrings FAILED\n" );
        return false;
    }

#if defined(_DEBUG) && defined(VERBOSE)
    OutputDebugString(szPath);
    OutputDebugStringA("\n");
#endif

    ScratchImage imageAlpha;
    hr = LoadFromDDSFile( szPath, DDS_FLAGS_NONE, nullptr, imageAlpha );
    if ( FAILED(hr) )
    {
        printe( "Failed loading dds (HRESULT %08X):\n%ls\n", static_cast<unsigned int>(hr), szPath );
        return false;
    }

    // Compute MSE between various images

    // Second MSE
    hr = ComputeMSE( *imageLogo.GetImage(0,0,0), *imageWin95.GetImage(0,0,0), mse, mseV );
    if ( FAILED(hr) )
    {
        success = false;
        printe( "Failed computing second MSE (HRESULT %08X):\n", static_cast<unsigned int>(hr) );
    }
    else if ( !IsEqual( mse, 0.435924f ) )
    {
        success = false;
        printe( "MSE = %f (%f %f %f %f)... 0.435924\n", mse, mseV[0], mseV[1], mseV[2], mseV[3] );
    }

    // Third MSE
    hr = ComputeMSE( *imageDX.GetImage(0,0,0), *imageAlpha.GetImage(0,0,0), mse, mseV );
    if ( FAILED(hr) )
    {
        success = false;
        printe( "Failed computing third MSE (HRESULT %08X):\n", static_cast<unsigned int>(hr) );
    }
    else if ( !IsEqual( mse, 0.728756f ) )
    {
        success = false;
        printe( "MSE = %f (%f %f %f %f)... 0.728756\n", mse, mseV[0], mseV[1], mseV[2], mseV[3] );
    }
#endif // !BUILD_BVT_ONLY

    // invalid args
    {
        ScratchImage image;
        Image null1 = {};
        Image null2 = {};
        null1.width = null1.height = null2.width = null2.height = 256;
        null1.format = null2.format = DXGI_FORMAT_R8G8B8A8_UNORM;

        hr = ComputeMSE(null1, null2, mse, nullptr);
        if (hr != E_POINTER)
        {
            success = false;
            printe("Failed invalid arg test (HRESULT %08X)\n", static_cast<unsigned int>(hr));
        }

        hr = ComputeMSE(*imageLogo.GetImage(0, 0, 0), null2, mse, nullptr);
        if (hr != E_POINTER)
        {
            success = false;
            printe("Failed invalid arg test B (HRESULT %08X)\n", static_cast<unsigned int>(hr));
        }

        hr = ComputeMSE(null1, *imageLogo.GetImage(0, 0, 0), mse, nullptr);
        if (hr != E_POINTER)
        {
            success = false;
            printe("Failed invalid arg test C (HRESULT %08X)\n", static_cast<unsigned int>(hr));
        }

        hr = ComputeMSE(*imageLogo.GetImage(0, 0, 0), *imageLogo.GetImage(0, 0, 0), mse, nullptr);
        if (FAILED(hr))
        {
            success = false;
            printe("Failed null mseV test (HRESULT %08X)\n", static_cast<unsigned int>(hr));
        }

        auto img = *imageLogo.GetImage(0, 0, 0);
        img.width = img.height = 4;
        hr = ComputeMSE(img, *imageLogo.GetImage(0, 0, 0), mse, nullptr);
        if (hr != E_INVALIDARG)
        {
            success = false;
            printe("Failed mismatch size test (HRESULT %08X)\n", static_cast<unsigned int>(hr));
        }

        img = *imageLogo.GetImage(0, 0, 0);
        img.format = DXGI_FORMAT_P8;
        hr = ComputeMSE(img, *imageLogo.GetImage(0, 0, 0), mse, nullptr);
        if (hr != HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED))
        {
            success = false;
            printe("Failed unsupported format test (HRESULT %08X)\n", static_cast<unsigned int>(hr));
        }
    }

    // TODO - image1 compressed, other uncompressed

    // TODO - image2 compressed, other uncompresssed

    return success;
}


//-------------------------------------------------------------------------------------
// EvaluateImage

namespace
{
    void eval_noop(const XMVECTOR*, size_t, size_t)
    {
    }
}

bool TEXTest::Test16()
{
    struct TestMedia
    {
        TexMetadata metadata;
        const wchar_t *fname;
        float maxLuminance;
        float maxLuminanceC;
    };

    static const TestMedia s_TestMedia[] =
    {
        // width height depth arraySize mipLevels miscFlags miscFlags2 format dimension | filename | float
        { { 256, 256, 1, 1, 9, 0, 0, DXGI_FORMAT_B8G8R8A8_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"reftexture.dds", 1.f, 1.f },
        { { 32, 32, 1, 1, 1, 0, 0, DXGI_FORMAT_B8G8R8A8_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"test8888.dds", 0.11f, 0.f },
        { { 32, 32, 4, 1, 1, 0, 0, DXGI_FORMAT_B8G8R8A8_UNORM, TEX_DIMENSION_TEXTURE3D }, MEDIA_PATH L"testvol8888.dds", 0.11f, 0.886275f },
        { { 32, 32, 1, 1, 1, 0, 0, DXGI_FORMAT_BC1_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"testdxt1.dds", 0.11f, 0.f },
        { { 200, 150, 1, 1, 1, 0, TEX_ALPHA_MODE_OPAQUE, DXGI_FORMAT_B5G5R5A1_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"test555.dds", 0.931935f, 0.f },
        { { 32, 32, 1, 1, 6, 0, 0, DXGI_FORMAT_B8G8R8A8_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"test8888mip.dds", 0.11f, 0.11f },
        { { 32, 32, 1, 6, 1, TEX_MISC_TEXTURECUBE, 0, DXGI_FORMAT_B8G8R8A8_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"testcube8888.dds", 0.11f, 0.962863f },
        { { 32, 32, 1, 6, 6, TEX_MISC_TEXTURECUBE, 0, DXGI_FORMAT_B8G8R8A8_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"testcube8888mip.dds", 0.11f, 0.962863f },
        { { 32, 32, 1, 6, 1, TEX_MISC_TEXTURECUBE, 0, DXGI_FORMAT_BC3_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"testcubedxt5.dds", 0.11f, 0.985806f },
        { { 32, 32, 1, 6, 6, TEX_MISC_TEXTURECUBE, 0, DXGI_FORMAT_BC3_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"testcubedxt5mip.dds", 0.11f, 0.985806f },
        { { 32, 32, 1, 1, 6, 0, 0, DXGI_FORMAT_BC1_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"testdxt1mip.dds", 0.11f, 0.11f },
        { { 32, 32, 4, 1, 6, 0, 0, DXGI_FORMAT_B8G8R8A8_UNORM, TEX_DIMENSION_TEXTURE3D }, MEDIA_PATH L"testvol8888mip.dds", 0.11f, 0.886275f },
        { { 32, 32, 4, 1, 6, 0, 0, DXGI_FORMAT_BC1_UNORM, TEX_DIMENSION_TEXTURE3D }, MEDIA_PATH L"testvoldxt1mip.dds", 0.11f, 0.936088f },

    #ifndef BUILD_BVT_ONLY
        { { 512, 256, 1, 1, 10, 0, 0, DXGI_FORMAT_R10G10B10A2_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"earth_A2B10G10R10.dds", 0.984360f, 0.984360f },
        { { 512, 256, 1, 1, 10, 0, 0, DXGI_FORMAT_R10G10B10A2_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"earth_A2R10G10B10.dds", 0.984360f, 0.984360f },
        { { 256, 256, 1, 1, 9, 0, 0, DXGI_FORMAT_BC7_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"bc7_unorm.dds", 1.f, 1.f },
        { { 256, 256, 1, 1, 9, 0, 0, DXGI_FORMAT_BC7_UNORM_SRGB, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"bc7_unorm_srgb.dds", 1.f, 1.f },
        { { 256, 256, 1, 1, 1, 0, 0, DXGI_FORMAT_B5G5R5A1_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"windowslogo_A1R5G5B5.dds", 1.f, 0.f },
        { { 256, 256, 1, 1, 1, 0, 0, DXGI_FORMAT_BC2_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"windowslogo_DXT3.dds", 1.f, 0.f },
        { { 256, 256, 1, 1, 1, 0, 0, DXGI_FORMAT_B5G6R5_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"windowslogo_R5G6B5.dds", 1.f, 0.f },
        { { 256, 256, 1, 1, 1, 0, TEX_ALPHA_MODE_OPAQUE, DXGI_FORMAT_R8G8B8A8_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"windowslogo_X8B8G8R8.dds", 1.f, 0.f },
        { { 256, 256, 1, 1, 1, 0, 0, DXGI_FORMAT_R8G8B8A8_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"windowslogo_A8R3G3B2.dds", 1.f, 0.f },
        { { 256, 256, 1, 1, 1, 0, 0, DXGI_FORMAT_R16G16B16A16_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"windowslogo_rgba16.dds", 1.f, 0.f },
        { { 256, 256, 1, 1, 1, 0, 0, DXGI_FORMAT_R16G16B16A16_FLOAT, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"windowslogo_rgba16f.dds", 1.f, 0.f },
        { { 256, 256, 1, 1, 1, 0, 0, DXGI_FORMAT_R32G32B32A32_FLOAT, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"windowslogo_rgba32f.dds", 1.f, 0.f },
        { { 256, 256, 1, 1, 1, 0, 0, DXGI_FORMAT_A8_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"alphaedge.dds", 0.f, 0.f },
        { { 256, 256, 1, 1, 1, 0, 0, DXGI_FORMAT_B4G4R4A4_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"windowslogo_A4L4.dds", 1.f, 0.f },
        { { 256, 256, 1, 1, 1, 0, TEX_ALPHA_MODE_OPAQUE, DXGI_FORMAT_B4G4R4A4_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"windowslogo_X4R4G4B4.dds", 1.f, 0.f },
        { { 256, 256, 1, 1, 1, 0, 0, DXGI_FORMAT_B4G4R4A4_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"windowslogo_A4R4G4B4.dds", 1.f, 0.f },
        { { 256, 256, 1, 1, 9, 0, 0, DXGI_FORMAT_R8G8B8A8_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"dx5_logo.dds", 0.968588f, 0.968588f },
        { { 256, 256, 1, 1, 9, 0, 0, DXGI_FORMAT_R8G8B8A8_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"win95.dds", 1.f, 1.f },
        { { 256, 256, 1, 6, 1, TEX_MISC_TEXTURECUBE, 0, DXGI_FORMAT_BC1_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"lobbycube.dds", 0.996452f, 1.f },
        { { 304, 268, 1, 1, 9, 0, 0, DXGI_FORMAT_B8G8R8A8_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"tree02S.dds", 0.731412f, 0.731412f },
        { { 304, 268, 1, 1, 9, 0, TEX_ALPHA_MODE_PREMULTIPLIED, DXGI_FORMAT_B8G8R8A8_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"tree02S_pmalpha.dds", 0.731412f, 0.731412f },
        { { 1024, 512, 1, 1, 11, 0, 0, DXGI_FORMAT_B8G8R8A8_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"earthdiffuse.dds", 0.970588f, 0.970588f },
        { { 800, 800, 1, 1, 1, 0, 0, DXGI_FORMAT_B8G8R8A8_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"SplashScreen2.dds", 0.910078f, 0.f },
        { { 200, 200, 1, 1, 1, 0, TEX_ALPHA_MODE_OPAQUE, DXGI_FORMAT_R8G8B8A8_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"lena.dds", 0.933569f, 0.f },
        { { 256, 256, 1, 1, 1, 0, 0, WIN11_DXGI_FORMAT_A4B4G4R4_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"windowslogo_191.dds", 1.f, 0.f },
    #endif
    };

    bool success = true;

    size_t ncount = 0;
    size_t npass = 0;

    for (size_t index = 0; index < std::size(s_TestMedia); ++index)
    {
        wchar_t szPath[MAX_PATH] = {};
        DWORD ret = ExpandEnvironmentStringsW(s_TestMedia[index].fname, szPath, MAX_PATH);
        if (!ret || ret > MAX_PATH)
        {
            printe("ERROR: ExpandEnvironmentStrings FAILED\n");
            return false;
        }

#if defined(_DEBUG) && defined(VERBOSE)
        OutputDebugString(szPath);
        OutputDebugStringA("\n");
#endif

        TexMetadata metadata;
        ScratchImage image;
        HRESULT hr = LoadFromDDSFile(szPath, DDS_FLAGS_NONE, &metadata, image);

        const TexMetadata* check = &s_TestMedia[index].metadata;
        if (FAILED(hr))
        {
            success = false;
            printe("Failed getting data from (HRESULT %08X):\n%ls\n", static_cast<unsigned int>(hr), szPath);
        }
        else if (memcmp(&metadata, check, sizeof(TexMetadata)) != 0)
        {
            success = false;
            printe("Metadata error in:\n%ls\n", szPath);
            printmeta(&metadata);
            printmetachk(check);
        }
        else
        {
            bool pass = true;

            XMVECTOR maxLum = XMVectorZero();

            hr = EvaluateImage(*image.GetImage(0, 0, 0), [&](const XMVECTOR* pixels, size_t width, size_t y)
            {
                UNREFERENCED_PARAMETER(y);

                assert(y <= metadata.height);

                for (size_t j = 0; j < width; ++j)
                {
                    static const XMVECTORF32 s_luminance = { { { 0.3f, 0.59f, 0.11f, 0.f } } };
                    static const XMVECTORF32 s_nitsNormalize = { { { 100.f, 100.f, 100.f, 1.f } } };

                    XMVECTOR v = *pixels++;

                    v = XMVectorDivide(v, s_nitsNormalize);
                    v = XMVectorSaturate(v);
                    v = XMVector3Dot(v, s_luminance);

                    maxLum = XMVectorMax(v, maxLum);
                }
            });
            if (FAILED(hr))
            {
                success = false;
                pass = false;
                printe("ERROR: EvaluateImage failed (%08X)\n%ls\n", static_cast<unsigned int>(hr), szPath);
            }
            else
            {
                float maxLuminance = XMVectorGetX(maxLum);
                maxLuminance *= 100.f;

                if (!IsEqual(maxLuminance, s_TestMedia[index].maxLuminance))
                {
                    success = false;
                    pass = false;
                    printe("ERROR: EvaluateImage result unexpected %f...%f\n%ls\n", maxLuminance, s_TestMedia[index].maxLuminance, szPath);
                }
            }

            //--- Complex transform -----------------------------------------------
            if (image.GetImageCount() > 1)
            {
                maxLum = XMVectorZero();

                hr = EvaluateImage(image.GetImages(), image.GetImageCount(), metadata, [&](const XMVECTOR* pixels, size_t width, size_t y)
                {
                    UNREFERENCED_PARAMETER(y);

                    assert(y <= metadata.height);

                    for (size_t j = 0; j < width; ++j)
                    {
                        static const XMVECTORF32 s_luminance = { { { 0.3f, 0.59f, 0.11f, 0.f } } };
                        static const XMVECTORF32 s_nitsNormalize = { { { 100.f, 100.f, 100.f, 1.f } } };

                        XMVECTOR v = *pixels++;

                        v = XMVectorDivide(v, s_nitsNormalize);
                        v = XMVectorSaturate(v);
                        v = XMVector3Dot(v, s_luminance);

                        maxLum = XMVectorMax(v, maxLum);
                    }
                });
                if (FAILED(hr))
                {
                    success = false;
                    pass = false;
                    printe("ERROR: EvaluateImage [complex] failed (%08X)\n%ls\n", static_cast<unsigned int>(hr), szPath);
                }
                else
                {
                    float maxLuminance = XMVectorGetX(maxLum);
                    maxLuminance *= 100.f;

                    if (!IsEqual(maxLuminance, s_TestMedia[index].maxLuminanceC))
                    {
                        success = false;
                        pass = false;
                        printe("ERROR: EvaluateImage [complex] result unexpected %f...%f\n%ls\n", maxLuminance, s_TestMedia[index].maxLuminanceC, szPath);
                    }
                }
            }

            if (pass)
                ++npass;

            // invalid arg
            if (!index)
            {
                ScratchImage result;
                hr = EvaluateImage(*image.GetImage(0, 0, 0), nullptr);
                if (hr != E_INVALIDARG)
                {
                    success = false;
                    printe("ERROR: EvaluateImage null func failed (%08X)\n", static_cast<unsigned int>(hr));
                }

                auto img = *image.GetImage(0, 0, 0);
                img.pixels = nullptr;
                hr = EvaluateImage(img, eval_noop);
                if (hr != E_POINTER)
                {
                    success = false;
                    printe("ERROR: EvaluateImage null pixels failed (%08X)\n", static_cast<unsigned int>(hr));
                }

                img = *image.GetImage(0, 0, 0);
                img.format = DXGI_FORMAT_UNKNOWN;
                hr = EvaluateImage(img, eval_noop);
                if (hr != E_INVALIDARG)
                {
                    success = false;
                    printe("ERROR: EvaluateImage invalid format failed (%08X)\n", static_cast<unsigned int>(hr));
                }

                img = *image.GetImage(0, 0, 0);
                img.format = DXGI_FORMAT_P8;
                hr = EvaluateImage(img, eval_noop);
                if (hr != HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED))
                {
                    success = false;
                    printe("ERROR: EvaluateImage unsupported format failed (%08X)\n", static_cast<unsigned int>(hr));
                }

            #if defined(_M_X64) || defined(_M_ARM64)
                img = *image.GetImage(0, 0, 0);
                img.width = INT64_MAX;
                hr = EvaluateImage(img, eval_noop);
                if (hr != E_INVALIDARG)
                {
                    success = false;
                    printe("ERROR: EvaluateImage too large failed (%08X)\n", static_cast<unsigned int>(hr));
                }
            #endif

                hr = EvaluateImage(image.GetImages(), image.GetImageCount(), metadata, nullptr);
                if (hr != E_INVALIDARG)
                {
                    success = false;
                    printe("ERROR: EvaluateImage [complex] null func failed (%08X)\n", static_cast<unsigned int>(hr));
                }

                hr = EvaluateImage(image.GetImages(), 0, metadata, eval_noop);
                if (hr != E_INVALIDARG)
                {
                    success = false;
                    printe("ERROR: EvaluateImage [complex] zero images failed (%08X)\n", static_cast<unsigned int>(hr));
                }

                auto mdata = metadata;
                mdata.format = DXGI_FORMAT_UNKNOWN;
                hr = EvaluateImage(image.GetImages(), image.GetImageCount(), mdata, eval_noop);
                if (hr != E_INVALIDARG)
                {
                    success = false;
                    printe("ERROR: EvaluateImage [complex] invalid format failed (%08X)\n", static_cast<unsigned int>(hr));
                }

                mdata = metadata;
                mdata.format = DXGI_FORMAT_P8;
                hr = EvaluateImage(image.GetImages(), image.GetImageCount(), mdata, eval_noop);
                if (hr != HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED))
                {
                    success = false;
                    printe("ERROR: EvaluateImage [complex] unsupported format failed (%08X)\n", static_cast<unsigned int>(hr));
                }

            #if defined(_M_X64) || defined(_M_ARM64)
                mdata = metadata;
                mdata.width = INT64_MAX;
                hr = EvaluateImage(image.GetImages(), image.GetImageCount(), mdata, eval_noop);
                if (hr != E_INVALIDARG)
                {
                    success = false;
                    printe("ERROR: EvaluateImage [complex] too large failed (%08X)\n", static_cast<unsigned int>(hr));
                }
            #endif

                mdata = metadata;
                mdata.depth = UINT16_MAX + 1;
                mdata.dimension = TEX_DIMENSION_TEXTURE3D;
                hr = EvaluateImage(image.GetImages(), image.GetImageCount(), mdata, eval_noop);
                if (hr != E_INVALIDARG)
                {
                    success = false;
                    printe("ERROR: EvaluateImage [complex] too many slices failed (%08X)\n", static_cast<unsigned int>(hr));
                }
            }

            ++ncount;
        }
    }

    print("%zu images tested, %zu images passed ", ncount, npass);

    // invalid args
    {
    #pragma warning(push)
    #pragma warning(disable:6385 6387)
        auto test = [](const XMVECTOR*, size_t, size_t) {};

        Image nullin = {};
        nullin.width = nullin.height = 256;
        nullin.format = DXGI_FORMAT_R8G8B8A8_UNORM;
        HRESULT hr = EvaluateImage(nullin, test);
        if (hr != E_INVALIDARG && hr != E_POINTER)
        {
            success = false;
            printe("Failed invalid arg test (%08X)\n", static_cast<unsigned int>(hr));
        }

        TexMetadata metadata = {};
        metadata.width = metadata.height = 256;
        metadata.format = DXGI_FORMAT_R8G8B8A8_UNORM;
        metadata.depth = metadata.arraySize = metadata.mipLevels = 1;
        metadata.dimension = TEX_DIMENSION_TEXTURE2D;
        hr = EvaluateImage(nullptr, 0, metadata, test);
        if (hr != E_INVALIDARG)
        {
            success = false;
            printe("Failed invalid arg complex test (%08X)\n", static_cast<unsigned int>(hr));
        }
    #pragma warning(pop)
    }

    return success;
}


//-------------------------------------------------------------------------------------
// TransformImage

namespace
{
    void xform_noop(XMVECTOR*, const XMVECTOR*, size_t, size_t)
    {
    }

    void xform_copy(_Out_writes_(width) XMVECTOR* outPixels, _In_reads_(width) const XMVECTOR* inPixels, size_t width, size_t y)
    {
        UNREFERENCED_PARAMETER(y);

        assert(inPixels != nullptr);
        assert(outPixels != nullptr);
        assert(width > 0);

        for (size_t j = 0; j < width; ++j)
        {
            outPixels[j] = inPixels[j];
        }
    }

    void xform_inverse(_Out_writes_(width) XMVECTOR* outPixels, _In_reads_(width) const XMVECTOR* inPixels, size_t width, size_t y)
    {
        UNREFERENCED_PARAMETER(y);

        assert(inPixels != nullptr);
        assert(outPixels != nullptr);
        assert(width > 0);

        for (size_t j = 0; j < width; ++j)
        {
            XMVECTOR orig = inPixels[j];
            XMVECTOR value = XMVectorSaturate(orig);
            value = XMVectorSubtract(g_XMOne, value);
            value = XMVectorSelect(orig, value, g_XMSelect1110); // Preserve original alpha channel
            outPixels[j] = value;
        }
    }
}

bool TEXTest::Test17()
{
    struct TestMedia
    {
        TexMetadata metadata;
        const wchar_t *fname;
        uint8_t copy_md5[16];
        uint8_t inverse_md5[16];
        uint8_t chromakey_md5[16];
    };

    static const TestMedia s_TestMedia[] =
    {
        // width height depth arraySize mipLevels miscFlags miscFlags2 format dimension | filename
            // copy_md5
            // inverse_md5
            // chromakey_md5
        { { 256, 256, 1, 1, 9, 0, 0, DXGI_FORMAT_B8G8R8A8_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"reftexture.dds",
            { 0x9d,0xf2,0x92,0xf3,0x17,0x9f,0x43,0xad,0x47,0xbe,0x57,0x0c,0x10,0x14,0x6d,0xa7 },
            { 0x74,0x67,0xf6,0x3c,0x61,0x8c,0xc7,0x98,0x6f,0x4a,0x7e,0x92,0x0b,0x03,0x0c,0x4c },
            { 0xea,0x69,0x1a,0xca,0xce,0x98,0x0b,0x7f,0x3a,0xb4,0x60,0x39,0x41,0xe0,0x1c,0x90 } },
        { { 32, 32, 1, 1, 1, 0, 0, DXGI_FORMAT_B8G8R8A8_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"test8888.dds",
            { 0x38,0x9b,0x4e,0x56,0x4f,0xd1,0x5f,0x0d,0x63,0x05,0x44,0x35,0xba,0x66,0xdd,0x9b },
            { 0x63,0x3b,0xa4,0x71,0x89,0xdd,0xc6,0x22,0xc1,0xb6,0xe6,0xb5,0x00,0x1d,0x92,0x74 },
            { 0x38,0x9b,0x4e,0x56,0x4f,0xd1,0x5f,0x0d,0x63,0x05,0x44,0x35,0xba,0x66,0xdd,0x9b /*same as copy*/ } },
        { { 32, 32, 4, 1, 1, 0, 0, DXGI_FORMAT_B8G8R8A8_UNORM, TEX_DIMENSION_TEXTURE3D }, MEDIA_PATH L"testvol8888.dds",
            { 0x4e,0xa9,0xb0,0x2b,0xfc,0x5f,0xbd,0x8a,0x0e,0x43,0x31,0x93,0xf5,0x82,0x19,0x87 },
            { 0xc2,0xd6,0x9d,0xa4,0xce,0xea,0x50,0x38,0xb0,0xe8,0x76,0x38,0x0f,0xb2,0x3c,0x90 },
            { 0x4e,0xa9,0xb0,0x2b,0xfc,0x5f,0xbd,0x8a,0x0e,0x43,0x31,0x93,0xf5,0x82,0x19,0x87 /*same as copy*/ } },
    #ifndef BUILD_BVT_ONLY
        { { 200, 150, 1, 1, 1, 0, TEX_ALPHA_MODE_OPAQUE, DXGI_FORMAT_B5G5R5A1_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"test555.dds",
            { 0x00,0x5c,0x5d,0x42,0x6c,0xed,0x64,0xc4,0xfd,0x2d,0xc5,0x67,0x89,0x2f,0x34,0x8c },
            { 0x42,0x84,0xfb,0x2c,0xf4,0x9c,0x4e,0x45,0x63,0x1b,0xd9,0x1e,0xa5,0x01,0x0c,0x38 },
            { 0x00,0x5c,0x5d,0x42,0x6c,0xed,0x64,0xc4,0xfd,0x2d,0xc5,0x67,0x89,0x2f,0x34,0x8c } /*same as copy*/},
        { { 32, 32, 1, 1, 6, 0, 0, DXGI_FORMAT_B8G8R8A8_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"test8888mip.dds",
            { 0x4c,0xe7,0x4a,0xd7,0x0f,0xee,0xfb,0x6e,0x5b,0x27,0xd1,0x5b,0x45,0xb9,0xd5,0x5a },
            { 0x93,0xde,0x1e,0x20,0x91,0xc6,0x46,0x8f,0x2b,0x96,0x1f,0xf4,0xef,0xac,0x23,0xbd },
            { 0x4c,0xe7,0x4a,0xd7,0x0f,0xee,0xfb,0x6e,0x5b,0x27,0xd1,0x5b,0x45,0xb9,0xd5,0x5a /*same as copy*/ } },
        { { 32, 32, 1, 6, 1, TEX_MISC_TEXTURECUBE, 0, DXGI_FORMAT_B8G8R8A8_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"testcube8888.dds",
            { 0x38,0x39,0x63,0x45,0x9a,0x28,0x85,0x96,0xcd,0x57,0x3e,0x38,0x60,0xcc,0xdc,0x99 },
            { 0x4c,0xbb,0x2d,0xdd,0xe9,0x8b,0xf6,0x53,0x38,0x11,0xb1,0xfa,0x1b,0x4f,0x67,0x04 },
            { 0x38,0x39,0x63,0x45,0x9a,0x28,0x85,0x96,0xcd,0x57,0x3e,0x38,0x60,0xcc,0xdc,0x99 /*same as copy*/ } },
        { { 32, 32, 1, 6, 6, TEX_MISC_TEXTURECUBE, 0, DXGI_FORMAT_B8G8R8A8_UNORM, TEX_DIMENSION_TEXTURE2D }, MEDIA_PATH L"testcube8888mip.dds",
            { 0xa6,0xd9,0xb8,0xcd,0x81,0x3c,0x30,0xd6,0xcd,0x57,0x81,0xd0,0x4a,0x87,0xdf,0x9f },
            { 0x70,0x0a,0xb9,0x4f,0xb8,0x2f,0x20,0x60,0x87,0x33,0x6f,0xed,0xfc,0x3b,0x8a,0x29 },
            { 0xa6,0xd9,0xb8,0xcd,0x81,0x3c,0x30,0xd6,0xcd,0x57,0x81,0xd0,0x4a,0x87,0xdf,0x9f /*same as copy*/ } },
        { { 32, 32, 4, 1, 6, 0, 0, DXGI_FORMAT_B8G8R8A8_UNORM, TEX_DIMENSION_TEXTURE3D }, MEDIA_PATH L"testvol8888mip.dds",
            { 0x4e,0x65,0xb5,0xc5,0x85,0x1f,0x1a,0x2e,0x2f,0x29,0xf2,0x9e,0x48,0x20,0xb7,0x87 },
            { 0x5c,0xc8,0x81,0x96,0x6d,0x7a,0xc2,0x7a,0x25,0x8a,0xfd,0xbb,0x8b,0xb4,0x9c,0x20 },
            { 0x4e,0x65,0xb5,0xc5,0x85,0x1f,0x1a,0x2e,0x2f,0x29,0xf2,0x9e,0x48,0x20,0xb7,0x87 /*same as copy*/ } },
    #endif
    };

    bool success = true;

    size_t ncount = 0;
    size_t npass = 0;

    for (size_t index = 0; index < std::size(s_TestMedia); ++index)
    {
        wchar_t szPath[MAX_PATH] = {};
        DWORD ret = ExpandEnvironmentStringsW(s_TestMedia[index].fname, szPath, MAX_PATH);
        if (!ret || ret > MAX_PATH)
        {
            printe("ERROR: ExpandEnvironmentStrings FAILED\n");
            return false;
        }

#if defined(_DEBUG) && defined(VERBOSE)
        OutputDebugString(szPath);
        OutputDebugStringA("\n");
#endif

        TexMetadata metadata;
        ScratchImage srcimage;
        HRESULT hr = LoadFromDDSFile(szPath, DDS_FLAGS_NONE, &metadata, srcimage);

        const TexMetadata* check = &s_TestMedia[index].metadata;
        if (FAILED(hr))
        {
            success = false;
            printe("Failed getting data from (HRESULT %08X):\n%ls\n", static_cast<unsigned int>(hr), szPath);
        }
        else if (memcmp(&metadata, check, sizeof(TexMetadata)) != 0)
        {
            success = false;
            printe("Metadata error in:\n%ls\n", szPath);
            printmeta(&metadata);
            printmetachk(check);
        }
        else
        {
            bool pass = true;

            // Verify the image data
            uint8_t digest[16];
            hr = MD5Checksum(srcimage, digest);
            if (FAILED(hr))
            {
                success = false;
                pass = false;
                printe("Failed computing MD5 checksum of image data (HRESULT %08X):\n%ls\n", static_cast<unsigned int>(hr), szPath);
            }
            else if (memcmp(digest, s_TestMedia[index].copy_md5, 16) != 0)
            {
                success = false;
                pass = false;
                printe("Failed comparing image MD5 checksum:\n%ls\n", szPath);
                printdigest("computed", digest);
                printdigest("expected", s_TestMedia[index].copy_md5);
            }

            // Identity transform
            {
                ScratchImage image;
                hr = TransformImage(*srcimage.GetImage(0, 0, 0), xform_copy, image);
                if (FAILED(hr))
                {
                    success = false;
                    pass = false;
                    printe("ERROR: TransformImage (copy) failed (%08X)\n%ls\n", static_cast<unsigned int>(hr), szPath);
                }
                else
                {
                    // TESTTEST-SaveScratchImage(L"C:\\Temp\\XXX.DDS", DDS_FLAGS_NONE, image);

                    if (srcimage.GetImageCount() == 1)
                    {
                        hr = MD5Checksum(image, digest);
                        if (FAILED(hr))
                        {
                            success = false;
                            pass = false;
                            printe("Failed computing MD5 checksum of image data (HRESULT %08X):\n%ls\n", static_cast<unsigned int>(hr), szPath);
                        }
                        else if (memcmp(digest, s_TestMedia[index].copy_md5, 16) != 0)
                        {
                            success = false;
                            pass = false;
                            printe("Failed comparing image MD5 checksum (copy):\n%ls\n", szPath);
                            printdigest("computed", digest);
                            printdigest("expected", s_TestMedia[index].copy_md5);
                        }
                    }
                }
            }

            // Inverse RGB
            {
                ScratchImage image;
                hr = TransformImage(*srcimage.GetImage(0, 0, 0), xform_inverse, image);
                if (FAILED(hr))
                {
                    success = false;
                    pass = false;
                    printe("ERROR: TransformImage (inverse) failed (%08X)\n%ls\n", static_cast<unsigned int>(hr), szPath);
                }
                else
                {
                    // TESTTEST-SaveScratchImage(L"C:\\Temp\\XXX.DDS", DDS_FLAGS_NONE, image);

                    if (srcimage.GetImageCount() == 1)
                    {
                        hr = MD5Checksum(image, digest);
                        if (FAILED(hr))
                        {
                            success = false;
                            pass = false;
                            printe("Failed computing MD5 checksum of image data (HRESULT %08X):\n%ls\n", static_cast<unsigned int>(hr), szPath);
                        }
                        else if (memcmp(digest, s_TestMedia[index].inverse_md5, 16) != 0)
                        {
                            success = false;
                            pass = false;
                            printe("Failed comparing image MD5 checksum (inverse):\n%ls\n", szPath);
                            printdigest("computed", digest);
                            printdigest("expected", s_TestMedia[index].inverse_md5);
                        }
                    }
                }
            }

            // Chroma-key
            {
                ScratchImage image;
                hr = TransformImage(*srcimage.GetImage(0, 0, 0), [&](XMVECTOR* outPixels, const XMVECTOR* inPixels, size_t width, size_t y)
                {
                    static const XMVECTORF32 s_chromaKey = { { { 0.f, 1.f, 0.f, 0.f } } };
                    static const XMVECTORF32 s_tolerance = { { { 0.2f, 0.2f, 0.2f, 0.f } } };

                    UNREFERENCED_PARAMETER(y);

                    assert(y <= metadata.height);

                    for (size_t j = 0; j < width; ++j)
                    {
                        XMVECTOR value = inPixels[j];

                        // For 'inverse alpha' swap the cases below
                        if (XMVector3NearEqual(value, s_chromaKey, s_tolerance))
                        {
                            value = g_XMZero;
                        }
                        else
                        {
                            value = XMVectorSelect(g_XMOne, value, g_XMSelect1110);
                        }

                        outPixels[j] = value;
                    }
                }, image);
                if (FAILED(hr))
                {
                    success = false;
                    pass = false;
                    printe("ERROR: TransformImage (colorkey) failed (%08X)\n%ls\n", static_cast<unsigned int>(hr), szPath);
                }
                else
                {
                    // TESTTEST-SaveScratchImage(L"C:\\Temp\\XXX.DDS", DDS_FLAGS_NONE, image);

                    if (srcimage.GetImageCount() == 1)
                    {
                        hr = MD5Checksum(image, digest);
                        if (FAILED(hr))
                        {
                            success = false;
                            pass = false;
                            printe("Failed computing MD5 checksum of image data (HRESULT %08X):\n%ls\n", static_cast<unsigned int>(hr), szPath);
                        }
                        else if (memcmp(digest, s_TestMedia[index].chromakey_md5, 16) != 0)
                        {
                            success = false;
                            pass = false;
                            printe("Failed comparing image MD5 checksum (colorkey):\n%ls\n", szPath);
                            printdigest("computed", digest);
                            printdigest("expected", s_TestMedia[index].chromakey_md5);
                        }
                    }
                }
            }

            //--- Complex transform -----------------------------------------------
            if (srcimage.GetImageCount() > 1)
            {
                // Identity transform
                {
                    ScratchImage imageComplex;
                    hr = TransformImage(srcimage.GetImages(), srcimage.GetImageCount(), srcimage.GetMetadata(), xform_copy, imageComplex);
                    if (FAILED(hr))
                    {
                        success = false;
                        pass = false;
                        printe("ERROR: TransformImage (copy complex) failed (%08X)\n%ls\n", static_cast<unsigned int>(hr), szPath);
                    }
                    else
                    {
                        // TESTTEST-SaveScratchImage(L"C:\\Temp\\XXX.DDS", DDS_FLAGS_NONE, imageComplex);

                        hr = MD5Checksum(imageComplex, digest);
                        if (FAILED(hr))
                        {
                            success = false;
                            pass = false;
                            printe("Failed computing MD5 checksum of image data (HRESULT %08X):\n%ls\n", static_cast<unsigned int>(hr), szPath);
                        }
                        else if (memcmp(digest, s_TestMedia[index].copy_md5, 16) != 0)
                        {
                            success = false;
                            pass = false;
                            printe("Failed comparing image MD5 checksum (copy complex):\n%ls\n", szPath);
                            printdigest("computed", digest);
                            printdigest("expected", s_TestMedia[index].copy_md5);
                        }
                    }
                }

                // Inverse RGB
                {
                    ScratchImage imageComplex;
                    hr = TransformImage(srcimage.GetImages(), srcimage.GetImageCount(), srcimage.GetMetadata(), xform_inverse, imageComplex);
                    if (FAILED(hr))
                    {
                        success = false;
                        pass = false;
                        printe("ERROR: TransformImage (inverse complex) failed (%08X)\n%ls\n", static_cast<unsigned int>(hr), szPath);
                    }
                    else
                    {
                        // TESTTEST-SaveScratchImage(L"C:\\Temp\\XXX.DDS", DDS_FLAGS_NONE, imageComplex);

                        hr = MD5Checksum(imageComplex, digest);
                        if (FAILED(hr))
                        {
                            success = false;
                            pass = false;
                            printe("Failed computing MD5 checksum of image data (HRESULT %08X):\n%ls\n", static_cast<unsigned int>(hr), szPath);
                        }
                        else if (memcmp(digest, s_TestMedia[index].inverse_md5, 16) != 0)
                        {
                            success = false;
                            pass = false;
                            printe("Failed comparing image MD5 checksum (inverse complex):\n%ls\n", szPath);
                            printdigest("computed", digest);
                            printdigest("expected", s_TestMedia[index].inverse_md5);
                        }
                    }
                }

                // Chroma-key
                {
                    ScratchImage imageComplex;
                    hr = TransformImage(srcimage.GetImages(), srcimage.GetImageCount(), srcimage.GetMetadata(),
                        [&](XMVECTOR* outPixels, const XMVECTOR* inPixels, size_t width, size_t y)
                    {
                        static const XMVECTORF32 s_chromaKey = { { { 0.f, 1.f, 0.f, 0.f } } };
                        static const XMVECTORF32 s_tolerance = { { { 0.2f, 0.2f, 0.2f, 0.f } } };

                        UNREFERENCED_PARAMETER(y);

                        assert(y <= metadata.height);

                        for (size_t j = 0; j < width; ++j)
                        {
                            XMVECTOR value = inPixels[j];

                            // For 'inverse alpha' swap the cases below
                            if (XMVector3NearEqual(value, s_chromaKey, s_tolerance))
                            {
                                value = g_XMZero;
                            }
                            else
                            {
                                value = XMVectorSelect(g_XMOne, value, g_XMSelect1110);
                            }

                            outPixels[j] = value;
                        }
                    }, imageComplex);
                    if (FAILED(hr))
                    {
                        success = false;
                        pass = false;
                        printe("ERROR: TransformImage (colorkey complex) failed (%08X)\n%ls\n", static_cast<unsigned int>(hr), szPath);
                    }
                    else
                    {
                        // TESTTEST-SaveScratchImage(L"C:\\Temp\\XXX.DDS", DDS_FLAGS_NONE, imageComplex);

                        hr = MD5Checksum(imageComplex, digest);
                        if (FAILED(hr))
                        {
                            success = false;
                            pass = false;
                            printe("Failed computing MD5 checksum of image data (HRESULT %08X):\n%ls\n", static_cast<unsigned int>(hr), szPath);
                        }
                        else if (memcmp(digest, s_TestMedia[index].chromakey_md5, 16) != 0)
                        {
                            success = false;
                            pass = false;
                            printe("Failed comparing image MD5 checksum (colorkey complex):\n%ls\n", szPath);
                            printdigest("computed", digest);
                            printdigest("expected", s_TestMedia[index].chromakey_md5);
                        }
                    }
                }
            }

            if (pass)
                ++npass;

            // invalid arg
            if (!index)
            {
                ScratchImage result;
                hr = TransformImage(*srcimage.GetImage(0, 0, 0), nullptr, result);
                if (hr != E_INVALIDARG)
                {
                    success = false;
                    printe("ERROR: TransformImage null func failed (%08X)\n", static_cast<unsigned int>(hr));
                }

                auto img = *srcimage.GetImage(0, 0, 0);
                img.pixels = nullptr;
                hr = TransformImage(img, xform_noop, result);
                if (hr != E_POINTER)
                {
                    success = false;
                    printe("ERROR: TransformImage null pixels failed (%08X)\n", static_cast<unsigned int>(hr));
                }

                img = *srcimage.GetImage(0, 0, 0);
                img.format = DXGI_FORMAT_UNKNOWN;
                hr = TransformImage(img, xform_noop, result);
                if (hr != E_INVALIDARG)
                {
                    success = false;
                    printe("ERROR: TransformImage invalid format failed (%08X)\n", static_cast<unsigned int>(hr));
                }

                img = *srcimage.GetImage(0, 0, 0);
                img.format = DXGI_FORMAT_BC3_UNORM;
                hr = TransformImage(img, xform_noop, result);
                if (hr != HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED))
                {
                    success = false;
                    printe("ERROR: TransformImage unsupported format failed (%08X)\n", static_cast<unsigned int>(hr));
                }

            #if defined(_M_X64) || defined(_M_ARM64)
                img = *srcimage.GetImage(0, 0, 0);
                img.width = INT64_MAX;
                hr = TransformImage(img, xform_noop, result);
                if (hr != E_INVALIDARG)
                {
                    success = false;
                    printe("ERROR: TransformImage too large failed (%08X)\n", static_cast<unsigned int>(hr));
                }
            #endif

                hr = TransformImage(srcimage.GetImages(), srcimage.GetImageCount(), metadata, nullptr, result);
                if (hr != E_INVALIDARG)
                {
                    success = false;
                    printe("ERROR: TransformImage [complex] null func failed (%08X)\n", static_cast<unsigned int>(hr));
                }

                hr = TransformImage(srcimage.GetImages(), 0, metadata, xform_noop, result);
                if (hr != E_INVALIDARG)
                {
                    success = false;
                    printe("ERROR: TransformImage [complex] zero images failed (%08X)\n", static_cast<unsigned int>(hr));
                }

                auto mdata = metadata;
                mdata.format = DXGI_FORMAT_UNKNOWN;
                hr = TransformImage(srcimage.GetImages(), srcimage.GetImageCount(), mdata, xform_noop, result);
                if (hr != E_INVALIDARG)
                {
                    success = false;
                    printe("ERROR: TransformImage [complex] invalid format failed (%08X)\n", static_cast<unsigned int>(hr));
                }

                mdata = metadata;
                mdata.format = DXGI_FORMAT_BC3_UNORM;
                hr = TransformImage(srcimage.GetImages(), srcimage.GetImageCount(), mdata, xform_noop, result);
                if (hr != HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED))
                {
                    success = false;
                    printe("ERROR: TransformImage [complex] unsupported format failed (%08X)\n", static_cast<unsigned int>(hr));
                }

            #if defined(_M_X64) || defined(_M_ARM64)
                mdata = metadata;
                mdata.width = INT64_MAX;
                hr = TransformImage(srcimage.GetImages(), srcimage.GetImageCount(), mdata, xform_noop, result);
                if (hr != E_INVALIDARG)
                {
                    success = false;
                    printe("ERROR: TransformImage [complex] too large failed (%08X)\n", static_cast<unsigned int>(hr));
                }
            #endif

                mdata = metadata;
                mdata.depth = UINT16_MAX + 1;
                mdata.dimension = TEX_DIMENSION_TEXTURE3D;
                hr = TransformImage(srcimage.GetImages(), srcimage.GetImageCount(), mdata, xform_noop, result);
                if (hr != E_INVALIDARG)
                {
                    success = false;
                    printe("ERROR: TransformImage [complex] too many slices failed (%08X)\n", static_cast<unsigned int>(hr));
                }
            }

            ++ncount;
        }
    }

    print("%zu images tested, %zu images passed ", ncount, npass);

    // invalid args
    {
    #pragma warning(push)
    #pragma warning(disable:6385 6387)
        ScratchImage image;
        Image nullin = {};
        nullin.width = nullin.height = 256;
        nullin.format = DXGI_FORMAT_R8G8B8A8_UNORM;
        HRESULT hr = TransformImage(nullin, xform_noop, image);
        if (hr != E_POINTER)
        {
            success = false;
            printe("Failed invalid arg test (HRESULT: %08X)\n", static_cast<unsigned int>(hr));
        }

        TexMetadata metadata = {};
        metadata.width = metadata.height = 256;
        metadata.format = DXGI_FORMAT_R8G8B8A8_UNORM;
        metadata.depth = metadata.arraySize = metadata.mipLevels = 1;
        metadata.dimension = TEX_DIMENSION_TEXTURE2D;
        hr = TransformImage(nullptr, 0, metadata, xform_noop, image);
        if (hr != E_INVALIDARG)
        {
            success = false;
            printe("Failed invalid arg [complex] test (HRESULT: %08X)\n", static_cast<unsigned int>(hr));
        }
    #pragma warning(pop)
    }

    return success;
}

//-------------------------------------------------------------------------------------
// Test coverage for CalculateMipLevels functions
bool TEXTest::Test22()
{
    bool success = true;

    // Test CalculateMipLevels function
    {
        // Test full mip chain calculation (mipLevels = 0)
        size_t mipLevels = 0;
        bool result = CalculateMipLevels(256, 256, mipLevels);
        if (!result || mipLevels != 9)
        {
            printe("ERROR: CalculateMipLevels failed for 256x256 full chain (expected 9, got %zu)\n", mipLevels);
            success = false;
        }

        // Test single level (mipLevels = 1)
        mipLevels = 1;
        result = CalculateMipLevels(256, 256, mipLevels);
        if (!result || mipLevels != 1)
        {
            printe("ERROR: CalculateMipLevels failed for single level (expected 1, got %zu)\n", mipLevels);
            success = false;
        }

        // Test valid partial mip chain
        mipLevels = 5;
        result = CalculateMipLevels(256, 256, mipLevels);
        if (!result || mipLevels != 5)
        {
            printe("ERROR: CalculateMipLevels failed for partial chain (expected 5, got %zu)\n", mipLevels);
            success = false;
        }

        // Test invalid mip count (too many levels)
        mipLevels = 20;
        result = CalculateMipLevels(256, 256, mipLevels);
        if (result)
        {
            printe("ERROR: CalculateMipLevels should have failed for too many mip levels\n");
            success = false;
        }

        // Test non-power-of-2 dimensions
        mipLevels = 0;
        result = CalculateMipLevels(100, 50, mipLevels);
        if (!result || mipLevels != 7)
        {
            printe("ERROR: CalculateMipLevels failed for non-power-of-2 dimensions\n");
            success = false;
        }

        // Test 1x1 texture
        mipLevels = 0;
        result = CalculateMipLevels(1, 1, mipLevels);
        if (!result || mipLevels != 1)
        {
            printe("ERROR: CalculateMipLevels failed for 1x1 texture (expected 1, got %zu)\n", mipLevels);
            success = false;
        }
    }

    // Test CalculateMipLevels3D function
    {
        // Test full 3D mip chain calculation
        size_t mipLevels = 0;
        bool result = CalculateMipLevels3D(64, 64, 64, mipLevels);
        if (!result || mipLevels != 7)
        {
            printe("ERROR: CalculateMipLevels3D failed for 64x64x64 full chain (expected 7, got %zu)\n", mipLevels);
            success = false;
        }

        // Test 3D single level
        mipLevels = 1;
        result = CalculateMipLevels3D(128, 128, 32, mipLevels);
        if (!result || mipLevels != 1)
        {
            printe("ERROR: CalculateMipLevels3D failed for single level (expected 1, got %zu)\n", mipLevels);
            success = false;
        }

        // Test 3D partial mip chain
        mipLevels = 4;
        result = CalculateMipLevels3D(32, 32, 16, mipLevels);
        if (!result || mipLevels != 4)
        {
            printe("ERROR: CalculateMipLevels3D failed for partial chain (expected 4, got %zu)\n", mipLevels);
            success = false;
        }

        // Test 3D invalid mip count
        mipLevels = 50;
        result = CalculateMipLevels3D(16, 16, 16, mipLevels);
        if (result)
        {
            printe("ERROR: CalculateMipLevels3D should have failed for too many mip levels\n");
            success = false;
        }

        // Test asymmetric 3D dimensions
        mipLevels = 0;
        result = CalculateMipLevels3D(256, 64, 32, mipLevels);
        if (!result || mipLevels != 9)
        {
            printe("ERROR: CalculateMipLevels3D failed for asymmetric dimensions\n");
            success = false;
        }
    }

    return success;
}
