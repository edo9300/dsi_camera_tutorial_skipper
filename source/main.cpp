#include <dirent.h>

#include <array>
#include <cerrno>
#include <cstdio>
#include <filesystem>
#include <string>
#include <format>
#include <memory>
#include <print>

#include <filesystem.h>
#include <nds.h>
#include <fat.h>

PrintConsole topScreen;
PrintConsole bottomScreen;

void wait_press_button_a(void)
{
    while (1)
    {
        swiWaitForVBlank();

        scanKeys();

        if (keysDown() & KEY_A)
            break;
    }
}

void wait_forever(void)
{
    while (1)
        swiWaitForVBlank();
}

[[noreturn]] static void abortWithError(std::string error)
{
	perror(error.c_str());
    while (1)
        swiWaitForVBlank();
}

std::array<uint8_t, 0x4c30> save_buff;

void read_save()
{
    FILE* f = fopen("nitro:/dsi-camera-post-tutorial.bin", "rb");
	if(!f)
	{
		abortWithError("failed to open donor save");
	}

	size_t r = fread(save_buff.data(), 1, 0x4c30, f);
	if(r != 0x4c30)
	{
		abortWithError("failed to read donor save");
	}

	fclose(f);
}

void write_camera_save()
{
    std::string_view camera = "484e49";
	std::shared_ptr<DIR> pdir{opendir("nand:/title/00030005"), closedir};
    if (!pdir) {
        abortWithError("opendir");
    }

	dirent* cur;
	while((cur = readdir(pdir.get())) != nullptr) {
        if (cur->d_type != DT_DIR)
            continue;

		std::string_view filename{cur->d_name};

		if(!filename.starts_with(camera))
			continue;

		auto sav_str = std::format("nand:/title/00030005/{}/data/private.sav", filename);
		std::println("Writing {}", sav_str);
		const char* mode = "wb+";
		if(access(sav_str.c_str(), F_OK) == 0)
		{
			mode = "rb+";
		}
		auto camera_save = fopen(sav_str.c_str(), mode);
		if(!camera_save) {
			abortWithError(std::format("failed to open {} for writing", sav_str));
		}
		if (ftruncate(fileno(camera_save), 0x80000) != 0) {
			fclose(camera_save);
			abortWithError(std::format("failed to truncate {} to the right size", sav_str));
		}
		fseek(camera_save, 0, SEEK_SET);
		auto written = fwrite(save_buff.data(), save_buff.size(), 1, camera_save);
		fclose(camera_save);
		if(written != 1)
			abortWithError("Faied to write save");
    }
}

int main()
{
    videoSetMode(MODE_0_2D);
    videoSetModeSub(MODE_0_2D);

    vramSetBankA(VRAM_A_MAIN_BG);
    vramSetBankC(VRAM_C_SUB_BG);

    consoleInit(&topScreen, 3,BgType_Text4bpp, BgSize_T_256x256, 31, 0, true, true);
    consoleInit(&bottomScreen, 3,BgType_Text4bpp, BgSize_T_256x256, 31, 0, false, true);

    consoleSelect(&topScreen);

    printf("Camera save writer\n");
	
	if(!isDSiMode()){
        abortWithError("This tool is only for dsi");
	}

	// we don't care about it succeeding
	auto _ = fatInitDefault();

    bool init_ok = nitroFSInit(nullptr);
    if (!init_ok)
    {
        abortWithError("nitroFSInit()");
    }

	if(!nandInit(false))
	{
        abortWithError("nandInit()");
	}

    consoleSelect(&bottomScreen);

	read_save();

    printf("Press A to write the save\n");
    wait_press_button_a();

	write_camera_save();

    printf("Done!\n");
    printf("\n");
    printf("Press START to exit to loader\n");

    while (1)
    {
        swiWaitForVBlank();

        scanKeys();

        uint32_t keys_down = keysDown();
        if (keys_down & KEY_START)
            break;
    }

    return 0;
}
