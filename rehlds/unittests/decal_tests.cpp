#include "precompiled.h"
#include "rehlds_tests_shared.h"
#include "cppunitlite/TestHarness.h"

#include <vector>

// Builds a single-lump WAD3 laid out like a client's tempdecal.wad:
// [wadinfo_t][miptex lump][lumpinfo_t], infotableofs + sizeof(lumpinfo_t) == file size
static std::vector<uint8> MakeSprayWad(int width, int height)
{
	const int pix = width * height;
	const int mipsize = pix + (pix >> 2) + (pix >> 4) + (pix >> 6);
	const int lumpsize = sizeof(miptex_t) + mipsize + 2 + 256 * 3 + 2; // header, mips, palette count, palette, pad
	const int infotableofs = sizeof(wadinfo_t) + lumpsize;

	std::vector<uint8> buf(infotableofs + sizeof(lumpinfo_t), 0);

	wadinfo_t *header = (wadinfo_t *)&buf[0];
	Q_memcpy(header->identification, "WAD3", 4);
	header->numlumps = 1;
	header->infotableofs = infotableofs;

	miptex_t *mip = (miptex_t *)&buf[sizeof(wadinfo_t)];
	Q_strcpy(mip->name, "{logo");
	mip->width = width;
	mip->height = height;
	mip->offsets[0] = sizeof(miptex_t);
	mip->offsets[1] = mip->offsets[0] + pix;
	mip->offsets[2] = mip->offsets[1] + (pix >> 2);
	mip->offsets[3] = mip->offsets[2] + (pix >> 4);

	uint8 *pal = (uint8 *)mip + sizeof(miptex_t) + mipsize;
	*(uint16 *)pal = 256;
	pal[2 + 765] = 0; // last color is pure blue: transparent decal
	pal[2 + 766] = 0;
	pal[2 + 767] = 0xFF;

	lumpinfo_t *lump = (lumpinfo_t *)&buf[infotableofs];
	lump->filepos = sizeof(wadinfo_t);
	lump->disksize = lumpsize;
	lump->size = lumpsize;
	lump->type = 0x43;
	Q_strcpy(lump->name, "{logo");

	return buf;
}

static lumpinfo_t *SprayLump(std::vector<uint8> &buf)
{
	return (lumpinfo_t *)&buf[((wadinfo_t *)&buf[0])->infotableofs];
}

static miptex_t *SprayMip(std::vector<uint8> &buf)
{
	return (miptex_t *)&buf[sizeof(wadinfo_t)];
}

static qboolean ValidateSpray(std::vector<uint8> &buf)
{
	// The byte-order helpers are set up by COM_Init, which the test engine doesn't run
	LittleLong = LongNoSwap;
	LittleShort = ShortNoSwap;
	LittleFloat = FloatNoSwap;

	return CustomDecal_Validate(&buf[0], (int)buf.size());
}

TEST(ValidSprays, CustomDecal, 1000)
{
	EngineInitializer engInitGuard;

	std::vector<uint8> small = MakeSprayWad(64, 64);
	CHECK("64x64 spray must pass", ValidateSpray(small) == TRUE);

	std::vector<uint8> large = MakeSprayWad(256, 256);
	CHECK("256x256 spray must pass", ValidateSpray(large) == TRUE);
}

#ifdef REHLDS_FIXES
// Production crash 2026-12-07: size + filepos wrapped negative, so the bound check passed and
// Cache_Alloc got 24 + 0x7FFFFFFF + 1 = -2147483624 and Sys_Error'd
TEST(OverflowingLumpSize, CustomDecal, 1000)
{
	EngineInitializer engInitGuard;

	std::vector<uint8> spray = MakeSprayWad(64, 64);
	SprayLump(spray)->size = 0x7FFFFFFF;
	SprayLump(spray)->disksize = 0x7FFFFFFF;
	CHECK("lump size near INT_MAX must be rejected", ValidateSpray(spray) == FALSE);

	spray = MakeSprayWad(64, 64);
	SprayLump(spray)->filepos = 0x7FFFFFF0;
	CHECK("lump offset past the info table must be rejected", ValidateSpray(spray) == FALSE);

	spray = MakeSprayWad(64, 64);
	SprayLump(spray)->filepos = -1;
	CHECK("negative lump offset must be rejected", ValidateSpray(spray) == FALSE);

	spray = MakeSprayWad(64, 64);
	SprayLump(spray)->filepos = -0x7FFFFFF0;
	CHECK("negative lump offset must be rejected", ValidateSpray(spray) == FALSE);
}

TEST(TruncatedFile, CustomDecal, 1000)
{
	EngineInitializer engInitGuard;

	std::vector<uint8> spray = MakeSprayWad(64, 64);
	spray.resize(4);
	CHECK("file smaller than a WAD header must be rejected", ValidateSpray(spray) == FALSE);
}

TEST(MipDataOutsideLump, CustomDecal, 1000)
{
	EngineInitializer engInitGuard;

	// Mip offsets that point past the lump would make Draw_MiptexTexture read the palette out of bounds
	std::vector<uint8> spray = MakeSprayWad(64, 64);
	miptex_t *mip = SprayMip(spray);
	mip->offsets[0] = 0x1000;
	mip->offsets[1] = mip->offsets[0] + 64 * 64;
	mip->offsets[2] = mip->offsets[1] + 32 * 32;
	mip->offsets[3] = mip->offsets[2] + 16 * 16;
	CHECK("mip offset past the lump must be rejected", ValidateSpray(spray) == FALSE);

	spray = MakeSprayWad(64, 64);
	mip = SprayMip(spray);
	mip->offsets[0] = -0x10000;
	mip->offsets[1] = mip->offsets[0] + 64 * 64;
	mip->offsets[2] = mip->offsets[1] + 32 * 32;
	mip->offsets[3] = mip->offsets[2] + 16 * 16;
	CHECK("negative mip offset must be rejected", ValidateSpray(spray) == FALSE);

	// A lump cut short of the palette
	spray = MakeSprayWad(64, 64);
	SprayLump(spray)->size -= 400;
	SprayLump(spray)->disksize -= 400;
	CHECK("lump without the full palette must be rejected", ValidateSpray(spray) == FALSE);
}
#endif
