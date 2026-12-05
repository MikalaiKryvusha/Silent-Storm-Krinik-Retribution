// Read the authored package's record through the staged upstream FileIO API.
// [TESTED: 2026-12-06 · Win32 record read and error diagnostics · testcases/reports/2026-12-06_port_fileio.md]
#include <cerrno>

#include "compat.h"
#include "FileIO/FilesPackage.h"

namespace {
constexpr FILE_ID recordId = 67;

int report(int status, const char* message)
{
    std::fprintf(stderr, "%s\n", message);
    return status;
}
}

int main(int argc, char** argv)
{
    if (argc != 2) return report(1, "usage: kr_fileio_probe <authored package>");

    // Upstream gives file-open and malformed-signature failures the same null result.
    // Probe for an OS error before handing the input to the upstream archive reader.
    std::FILE* file = std::fopen(argv[1], "rb");
    if (!file) {
        return errno == ENOENT ? report(2, "package missing") : report(4, "cannot open package");
    }
    if (std::fclose(file) != 0) return report(4, "cannot close package");

    CPtr<IFilesPackage> package = OpenFilesPackage(argv[1]);
    if (!package) return report(3, "invalid package");
    if (!DoesFileExist(package, recordId)) return report(5, "record missing");

    try {
        CPackageStream stream(package, recordId);
        const int length = stream.GetSize();
        std::vector<unsigned char> data(length);
        if (!data.empty()) stream.Read(data.data(), data.size());
        std::printf("id=%d bytes=%d data=", recordId, length);
        for (const unsigned char value : data) std::printf("%02x", static_cast<unsigned int>(value));
        std::putchar('\n');
    } catch (const SFileIOError&) {
        return report(6, "cannot read record");
    }
}
