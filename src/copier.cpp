#include "copier.hpp"

#include <array>
#include <fstream>
#include <iomanip>
#include <memory>
#include <sstream>
#include <system_error>
#include <openssl/evp.h>

namespace fs = std::filesystem;

namespace bdc {
namespace {

using DigestContext = std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)>;

std::string digest_hex(const fs::path& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error("Cannot open file for hashing: " + path.string());

    DigestContext context(EVP_MD_CTX_new(), EVP_MD_CTX_free);
    if (!context || EVP_DigestInit_ex(context.get(), EVP_sha256(), nullptr) != 1)
        throw std::runtime_error("OpenSSL could not initialize SHA-256");

    std::array<char, 1024 * 1024> buffer{};
    while (input) {
        input.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
        const auto count = input.gcount();
        if (count > 0 && EVP_DigestUpdate(context.get(), buffer.data(), static_cast<std::size_t>(count)) != 1)
            throw std::runtime_error("OpenSSL SHA-256 update failed");
    }
    if (!input.eof()) throw std::runtime_error("Read error while hashing: " + path.string());

    std::array<unsigned char, EVP_MAX_MD_SIZE> digest{};
    unsigned int length = 0;
    if (EVP_DigestFinal_ex(context.get(), digest.data(), &length) != 1)
        throw std::runtime_error("OpenSSL SHA-256 finalization failed");

    std::ostringstream result;
    result << std::hex << std::setfill('0');
    for (unsigned int i = 0; i < length; ++i) result << std::setw(2) << static_cast<unsigned int>(digest[i]);
    return result.str();
}

bool valid_source(const fs::path& source, std::string& error) {
    std::error_code ec;
    if (!fs::exists(source, ec) || ec || !fs::is_directory(source, ec) || ec) {
        error = "Source must be an existing directory";
        return false;
    }
    return true;
}

} // namespace

std::string sha256_file(const fs::path& path) { return digest_hex(path); }

OperationResult copy_tree(const fs::path& source, const fs::path& destination) {
    OperationResult result;
    std::string error;
    if (!valid_source(source, error)) { result.message = error; return result; }

    const fs::path src = fs::weakly_canonical(source);
    const fs::path dst = fs::absolute(destination).lexically_normal();
    if (dst == src || std::mismatch(src.begin(), src.end(), dst.begin(), dst.end()).first == src.end()) {
        result.message = "Destination must not be inside the source tree";
        return result;
    }

    std::error_code ec;
    fs::create_directories(dst, ec);
    if (ec) { result.message = "Cannot create destination: " + ec.message(); return result; }

    try {
        for (fs::recursive_directory_iterator it(src, fs::directory_options::skip_permission_denied), end; it != end; ++it) {
            const auto status = it->symlink_status();
            if (fs::is_symlink(status)) { if (it->is_directory(ec)) it.disable_recursion_pending(); continue; }
            const auto relative = fs::relative(it->path(), src);
            const auto target = dst / relative;
            if (fs::is_directory(status)) {
                fs::create_directories(target);
            } else if (fs::is_regular_file(status)) {
                fs::create_directories(target.parent_path());
                fs::copy_file(it->path(), target, fs::copy_options::overwrite_existing);
                ++result.files;
                result.bytes += fs::file_size(target);
            }
        }
    } catch (const std::exception& ex) {
        result.message = ex.what();
        return result;
    }
    result.success = true;
    result.message = "File copy completed";
    return result;
}

OperationResult verify_tree(const fs::path& source, const fs::path& destination) {
    OperationResult result;
    std::string error;
    if (!valid_source(source, error)) { result.message = error; return result; }
    if (!fs::exists(destination) || !fs::is_directory(destination)) {
        result.message = "Destination must be an existing directory";
        return result;
    }

    try {
        for (fs::recursive_directory_iterator it(source, fs::directory_options::skip_permission_denied), end; it != end; ++it) {
            if (!it->is_regular_file() || it->is_symlink()) continue;
            const auto relative = fs::relative(it->path(), source);
            const auto target = destination / relative;
            if (!fs::is_regular_file(target)) { result.message = "Missing destination file: " + relative.string(); return result; }
            const auto source_size = fs::file_size(it->path());
            const auto target_size = fs::file_size(target);
            if (source_size != target_size || digest_hex(it->path()) != digest_hex(target)) {
                result.message = "Content mismatch: " + relative.string();
                return result;
            }
            ++result.files;
            result.bytes += source_size;
        }
    } catch (const std::exception& ex) {
        result.message = ex.what();
        return result;
    }
    result.success = true;
    result.message = "SHA-256 verification passed";
    return result;
}

} // namespace bdc
