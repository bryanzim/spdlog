#pragma once

#include <cstddef>
#include <filesystem>
#include <string>

[[nodiscard]] std::size_t count_files(const std::string& folder);

void prepare_logdir();

[[nodiscard]] std::string file_contents(const std::filesystem::path& filename);

// std::size_t count_lines(const std::string &filename);
[[nodiscard]] std::size_t count_lines(const std::filesystem::path& filename);

void require_message_count(const std::filesystem::path& filename, const std::size_t messages);

[[nodiscard]] std::size_t get_filesize(const std::string& filename);

[[nodiscard]] bool ends_with(const std::string& value, const std::string& ending);
