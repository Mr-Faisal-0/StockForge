#pragma once

#include <string>

namespace stockforge {

/**
 * @brief Computes lowercase hexadecimal SHA-256 digest of input bytes.
 */
std::string sha256Hex(const std::string& input);

/**
 * @brief Verifies a plaintext password against a stored SHA-256 hex digest in constant time.
 */
bool verifyPasswordHash(const std::string& plaintext, const std::string& expected_hex);

}  // namespace stockforge
