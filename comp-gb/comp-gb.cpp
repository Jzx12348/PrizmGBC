// PrizmGBC GBZ compressor
// Independently implemented container writer using the separately licensed ZX7 codec.
// Usage: comp-gb input.gb [output.gbz]
//        comp-gb -o output.gbz input.gbc

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include "zx7/zx7.h"

namespace {
const std::size_t kHeaderSize = 0x180;
const std::size_t kPageSize = 4096;
const std::size_t kOverlapSize = 2;
const std::size_t kEncodedPageSize = kPageSize + kOverlapSize;
const std::size_t kMaximumRomSize = 4u * 1024u * 1024u;
const unsigned int kCompressionLimit = 3700;

bool writeU16BE(std::ostream& out, unsigned int value) {
    const char bytes[2] = { static_cast<char>((value >> 8) & 0xFF),
                            static_cast<char>(value & 0xFF) };
    out.write(bytes, sizeof(bytes));
    return static_cast<bool>(out);
}

bool hasSupportedExtension(const std::string& path) {
    const std::string::size_type dot = path.find_last_of('.');
    if (dot == std::string::npos) return false;
    std::string extension = path.substr(dot);
    std::transform(extension.begin(), extension.end(), extension.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return extension == ".gb" || extension == ".gbc";
}

void printUsage(const char* executable) {
    std::cout << "PrizmGBC GBZ ROM compressor\n"
              << "Usage: " << executable << " input.gb [output.gbz]\n"
              << "       " << executable << " -o output.gbz input.gbc\n";
}
}

int main(int argc, char** argv) {
    if (argc == 2 && (!std::strcmp(argv[1], "--help") ||
                      !std::strcmp(argv[1], "-h"))) {
        printUsage(argv[0]);
        return 0;
    }

    std::string inputPath, outputPath;
    if (argc == 2) {
        inputPath = argv[1];
    } else if (argc == 3 && std::strcmp(argv[1], "-o")) {
        inputPath = argv[1];
        outputPath = argv[2];
    } else if (argc == 4 && !std::strcmp(argv[1], "-o")) {
        outputPath = argv[2];
        inputPath = argv[3];
    } else {
        printUsage(argv[0]);
        return 2;
    }

    if (!hasSupportedExtension(inputPath)) {
        std::cerr << "Error: input must be a .gb or .gbc ROM.\n";
        return 2;
    }
    if (outputPath.empty()) {
        outputPath = inputPath;
        outputPath.replace(outputPath.find_last_of('.'), std::string::npos, ".gbz");
    }
    if (inputPath == outputPath) {
        std::cerr << "Error: input and output paths must be different.\n";
        return 2;
    }

    std::ifstream input(inputPath.c_str(), std::ios::binary);
    if (!input) {
        std::cerr << "Error: could not open input ROM: " << inputPath << "\n";
        return 1;
    }
    input.seekg(0, std::ios::end);
    const std::streamoff endPosition = input.tellg();
    if (endPosition < 0) {
        std::cerr << "Error: could not determine ROM size.\n";
        return 1;
    }
    const std::size_t romSize = static_cast<std::size_t>(endPosition);
    if (romSize < kHeaderSize || romSize > kMaximumRomSize ||
        romSize % kPageSize != 0) {
        std::cerr << "Error: ROM size must be a multiple of 4096 bytes, "
                  << "at least 0x180 bytes and no larger than 4 MiB.\n";
        return 1;
    }

    input.seekg(0, std::ios::beg);
    std::vector<unsigned char> rom(romSize);
    input.read(reinterpret_cast<char*>(&rom[0]),
               static_cast<std::streamsize>(rom.size()));
    if (!input) {
        std::cerr << "Error: could not read the complete ROM.\n";
        return 1;
    }
    input.close();

    const unsigned int pageCount = static_cast<unsigned int>(romSize / kPageSize);
    if (pageCount > 0xFFFFu) {
        std::cerr << "Error: ROM contains too many pages for the GBZ format.\n";
        return 1;
    }

    const std::string temporaryPath = outputPath + ".tmp";
    std::ofstream output(temporaryPath.c_str(),
                         std::ios::binary | std::ios::trunc);
    if (!output) {
        std::cerr << "Error: could not create output file: " << temporaryPath << "\n";
        return 1;
    }

    // GBZ layout: raw 0x180-byte header, BE page count, BE page-size table,
    // then page payloads. Each payload is 4096 bytes plus two overlap bytes.
    output.write(reinterpret_cast<const char*>(&rom[0]), kHeaderSize);
    if (!writeU16BE(output, pageCount)) {
        std::cerr << "Error: failed writing GBZ header.\n";
        output.close(); std::remove(temporaryPath.c_str()); return 1;
    }

    const std::streamoff tablePosition = static_cast<std::streamoff>(kHeaderSize + 2);
    for (unsigned int i = 0; i < pageCount; ++i) {
        if (!writeU16BE(output, 0)) {
            std::cerr << "Error: failed reserving GBZ page table.\n";
            output.close(); std::remove(temporaryPath.c_str()); return 1;
        }
    }

    std::vector<unsigned short> pageSizes(pageCount, 0);
    std::vector<unsigned char> page(kEncodedPageSize, 0xFF);
    for (unsigned int index = 0; index < pageCount; ++index) {
        const std::size_t offset = static_cast<std::size_t>(index) * kPageSize;
        std::copy(rom.begin() + offset, rom.begin() + offset + kPageSize, page.begin());

        // Two-byte instruction overlap. Reset it on every iteration so the
        // final page uses deterministic 0xFF padding, not the previous page's tail.
        page[kPageSize] = 0xFF;
        page[kPageSize + 1] = 0xFF;
        if (offset + kEncodedPageSize <= rom.size()) {
            page[kPageSize] = rom[offset + kPageSize];
            page[kPageSize + 1] = rom[offset + kPageSize + 1];
        } else if (offset + kPageSize < rom.size()) {
            page[kPageSize] = rom[offset + kPageSize];
        }

        unsigned char* compressedPage = NULL;
        const unsigned int compressedSize = ZX7Compress(
            &page[0], static_cast<unsigned int>(page.size()), &compressedPage);
        const bool useCompressed = compressedPage && compressedSize > 0 &&
            compressedSize < kCompressionLimit && compressedSize <= 0xFFFFu;

        if (useCompressed) {
            output.write(reinterpret_cast<const char*>(compressedPage), compressedSize);
            pageSizes[index] = static_cast<unsigned short>(compressedSize);
        } else {
            output.write(reinterpret_cast<const char*>(&page[0]), page.size());
            pageSizes[index] = static_cast<unsigned short>(page.size());
        }
        std::free(compressedPage);

        if (!output) {
            std::cerr << "\nError: failed while writing page " << (index + 1) << ".\n";
            output.close(); std::remove(temporaryPath.c_str()); return 1;
        }
        std::cout << "\rCompressing pages: " << (index + 1) << "/" << pageCount
                  << std::flush;
    }

    output.seekp(tablePosition, std::ios::beg);
    for (unsigned int i = 0; i < pageCount; ++i) {
        if (!writeU16BE(output, pageSizes[i])) {
            std::cerr << "\nError: failed finalising GBZ page table.\n";
            output.close(); std::remove(temporaryPath.c_str()); return 1;
        }
    }

    output.flush();
    const bool writeSucceeded = static_cast<bool>(output);
    output.close();
    if (!writeSucceeded || !output) {
        std::cerr << "\nError: could not finish writing the GBZ file.\n";
        std::remove(temporaryPath.c_str()); return 1;
    }

    std::remove(outputPath.c_str());
    if (std::rename(temporaryPath.c_str(), outputPath.c_str()) != 0) {
        std::cerr << "\nError: could not move the completed file to "
                  << outputPath << ".\n";
        std::remove(temporaryPath.c_str()); return 1;
    }

    std::cout << "\nCreated " << outputPath << " from " << inputPath
              << " (" << pageCount << " pages).\n";
    return 0;
}
