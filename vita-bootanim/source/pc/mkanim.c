#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <inttypes.h>
#include <stdint.h>
#include <unistd.h>

#include "../kernel/vita-bootanim.h"

#define MAX_RCF_SIZE (108U * 1024U * 1024U)

uint32_t getSz(const char* src) {
    FILE* fp = fopen(src, "rb");
    if (fp == NULL)
        return 0;
    fseek(fp, 0L, SEEK_END);
    long pos = ftell(fp);
    fclose(fp);
    return (pos > 0) ? (uint32_t)pos : 0;
}

static int appendFile(const char* dst_path, const char* src_path) {
    FILE* src = fopen(src_path, "rb");
    if (src == NULL)
        return -1;
    FILE* dst = fopen(dst_path, "ab");
    if (dst == NULL) {
        fclose(src);
        return -1;
    }

    uint8_t buf[16384];
    size_t n;
    int status = 0;
    while ((n = fread(buf, 1, sizeof(buf), src)) > 0) {
        if (fwrite(buf, 1, n, dst) != n) {
            status = -1;
            break;
        }
    }
    if (ferror(src))
        status = -1;

    fclose(dst);
    fclose(src);
    return status;
}

static int appendFrame(const char* rcf_path, const char* gz_path) {
    uint32_t frame_size = getSz(gz_path);
    if (frame_size == 0)
        return -1;

    FILE* fp = fopen(rcf_path, "ab");
    if (fp == NULL)
        return -1;
    size_t wrote = fwrite(&frame_size, sizeof(frame_size), 1, fp);
    fclose(fp);
    if (wrote != 1)
        return -1;

    return appendFile(rcf_path, gz_path);
}

static void printHelp(const char* prog) {
    printf("usage: %s [animation options] ...\n", prog);
    printf(" available options : \n");
    printf(" -height X : sets animation height to X\n");
    printf(" -width X : sets animation width to X\n");
    printf(" -logo X : replaces default logo with X\n");
    printf(" -priority X : sets thread priority to X (higher X=lower priority=less bootloop risk)\n");
    printf(" -compression X : sets compression level to X (1-9, lower=faster)\n");
    printf(" -cache_fb : enable caching (faster, more artifacts)\n");
    printf(" -wipe_cache : clean cache after every frame (slower, less artifacts)\n");
    printf(" -wait_vblank : waits for VBLANK before updating the FB\n");
    printf(" -swap_fb : swap between two framebuffers (?slower?, less artifacts)\n");
    printf(" -sram : stay in camera SRAM (not compatible with swap_fb and logo)\n");
    printf(" -loop : loop animation until boot is finished\n");
    printf("example: %s -width 512 -height 272 -logo big.png -cache_fb -swap_fb -wipe_cache -priority 1\n", prog);
    printf("supported res: 960x544, 768x408 (only 720x408 mapped!), 640x368 and 512x272 (only 480x272 mapped!)\n");
}

int main(int argc, char** argv) {
    char* end_logo = NULL;
    animation_header header;
    memset(&header, 0, sizeof(animation_header));
    header.anim_w = 960;
    header.anim_h = 544;
    int compression = 6;

    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-height")) {
            if (i + 1 >= argc) {
                fprintf(stderr, "ERROR: -height requires a value\n");
                return -1;
            }
            header.anim_h = (uint16_t)atoi(argv[++i]);
        } else if (!strcmp(argv[i], "-width")) {
            if (i + 1 >= argc) {
                fprintf(stderr, "ERROR: -width requires a value\n");
                return -1;
            }
            header.anim_w = (uint16_t)atoi(argv[++i]);
        } else if (!strcmp(argv[i], "-logo")) {
            if (i + 1 >= argc) {
                fprintf(stderr, "ERROR: -logo requires a file path\n");
                return -1;
            }
            end_logo = argv[++i];
        } else if (!strcmp(argv[i], "-priority")) {
            if (i + 1 >= argc) {
                fprintf(stderr, "ERROR: -priority requires a value\n");
                return -1;
            }
            header.priority = (uint8_t)atoi(argv[++i]);
        } else if (!strcmp(argv[i], "-compression")) {
            if (i + 1 >= argc) {
                fprintf(stderr, "ERROR: -compression requires a value (1-9)\n");
                return -1;
            }
            compression = atoi(argv[++i]);
            if (compression < 1 || compression > 9) {
                fprintf(stderr, "ERROR: -compression must be between 1 and 9\n");
                return -1;
            }
        } else if (!strcmp(argv[i], "-cache_fb")) {
            header.cache = 1;
        } else if (!strcmp(argv[i], "-wipe_cache")) {
            header.sweep = 1;
        } else if (!strcmp(argv[i], "-wait_vblank")) {
            header.vblank = 1;
        } else if (!strcmp(argv[i], "-swap_fb")) {
            header.swap = 1;
        } else if (!strcmp(argv[i], "-sram")) {
            header.sram = 1;
        } else if (!strcmp(argv[i], "-loop")) {
            header.loop = 1;
        } else if (!strcmp(argv[i], "-help")) {
            printHelp(argv[0]);
            return 0;
        } else {
            fprintf(stderr, "WARNING: unknown option '%s' (ignored)\n", argv[i]);
        }
    }

    if (header.anim_w == 0 || header.anim_h == 0) {
        fprintf(stderr, "ERROR: width and height must be greater than 0\n");
        return -1;
    }

    if (header.sram && (header.swap || end_logo)) {
        fprintf(stderr, "WARNING: -sram is not compatible with -swap_fb or -logo\n");
    }

    if (!getSz("boot_animation.gif")) {
        fprintf(stderr, "ERROR: could not find boot_animation.gif!\n");
        return -1;
    }

    unlink("boot.rcf");

    printf("converting boot_animation.gif to a supported gif type...\n");
    system("magick boot_animation.gif -coalesce boot.gif");

    if (!getSz("boot.gif")) {
        fprintf(stderr, "ERROR: do you have ImageMagick and GZIP installed?\n");
#if defined(_WIN32) || defined(WINDOWS)
        fprintf(stderr, "https://imagemagick.org/script/download.php\n - make sure ImageMagick (magick) is added to PATH\n");
#endif
        return -1;
    }

    printf("extracting gif frames...\n");
    system("magick boot.gif frame.png");
    unlink("boot.gif");

    printf("converting frames to RGBA...\n");
    char file_name[64], command[512];
    int cur_frame = 0;
    FILE* fp = fopen("frame-0.png", "rb");
    if (fp == NULL) {
        /* Handle single-frame GIFs where ImageMagick outputs frame.png */
        fp = fopen("frame.png", "rb");
        if (fp != NULL) {
            fclose(fp);
            snprintf(command, sizeof(command),
                     "magick frame.png -resize %ux%u! -depth 8 fr_%04d.rgba",
                     header.anim_w, header.anim_h, cur_frame);
            system(command);
            unlink("frame.png");
            cur_frame++;
        }
    } else {
        fclose(fp);
        while (1) {
            snprintf(file_name, sizeof(file_name), "frame-%d.png", cur_frame);
            fp = fopen(file_name, "rb");
            if (fp == NULL)
                break;
            fclose(fp);
            snprintf(command, sizeof(command),
                     "magick \"%s\" -resize %ux%u! -depth 8 fr_%04d.rgba",
                     file_name, header.anim_w, header.anim_h, cur_frame);
            system(command);
            unlink(file_name);
            cur_frame++;
        }
    }

    if (cur_frame == 0) {
        fprintf(stderr, "ERROR: no frames were extracted from boot_animation.gif\n");
        return -1;
    }

    if (end_logo) {
        if (!getSz(end_logo)) {
            fprintf(stderr, "ERROR: could not find logo file '%s'\n", end_logo);
            return -1;
        }
        snprintf(command, sizeof(command),
                 "magick \"%s\" -resize 960x544! -depth 8 end_logo.rgba",
                 end_logo);
        system(command);
    }

    header.frame_count = cur_frame;

    printf("compressing frames...\n");
    for (int i = 0; i < header.frame_count; i++) {
        snprintf(file_name, sizeof(file_name), "fr_%04d.rgba", i);
        snprintf(command, sizeof(command), "gzip -%d \"%s\"", compression, file_name);
        system(command);
        unlink(file_name);
    }

    if (end_logo) {
        snprintf(command, sizeof(command), "gzip -%d end_logo.rgba", compression);
        system(command);
        unlink("end_logo.rgba");
    }

    printf("creating the boot animation [HEADER]...\n");
    header.magic = RCF_MAGIC;
    header.version = ANIM_VERSION;
    header.fullres_frame = (end_logo != NULL);
    fp = fopen("boot.rcf", "wb");
    if (fp == NULL) {
        fprintf(stderr, "ERROR: could not create boot.rcf\n");
        return -1;
    }
    fwrite(&header, sizeof(animation_header), 1, fp);
    fclose(fp);

    printf("creating the boot animation [BODY]...\n");
    if (end_logo) {
        if (appendFrame("boot.rcf", "end_logo.rgba.gz") < 0)
            fprintf(stderr, "WARNING: failed to append end_logo.rgba.gz\n");
        unlink("end_logo.rgba.gz");
    }
    for (int i = 0; i < header.frame_count; i++) {
        snprintf(file_name, sizeof(file_name), "fr_%04d.rgba.gz", i);
        if (appendFrame("boot.rcf", file_name) < 0)
            fprintf(stderr, "WARNING: failed to append %s\n", file_name);
        unlink(file_name);
    }

    uint32_t rcf_size = getSz("boot.rcf");
    if (rcf_size < 0x20) {
        fprintf(stderr, "CHECK ERROR: An error occured, do you have GZIP installed?\n");
        return -1;
    }
    if (rcf_size > MAX_RCF_SIZE) {
        fprintf(stderr, "WARNING: boot.rcf is %u bytes (> 108 MiB limit for PS Vita!)\n", rcf_size);
    }

    printf("all done! (%d frames, %u bytes)\n", header.frame_count, rcf_size);
    return 0;
}
