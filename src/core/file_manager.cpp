#include "file_manager.h"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <iostream>

namespace fs = std::filesystem;

FileManager::FileManager()
    : current_path_(fs::path(getenv("HOME"))),  // ← Старт в ~/
      selected_index_(0),
      transfer_in_progress_(false),
      scroll_offset_(0),
      scroll_counter_(0),
      scroll_speed_(20) {
    load_directory(current_path_);
}

bool FileManager::load_directory(const std::string& path) {
    if (!fs::exists(path) || !fs::is_directory(path)) {
        return false;
    }

    fs::directory_iterator it;
    try {
        it = fs::directory_iterator(path);
    } catch (const std::exception& e) {
        std::cerr << "Cannot read directory: " << path << std::endl;
        return false;
    }

    current_path_ = path;
    entries_.clear();
    selected_index_ = 0;

    for (const auto& entry : it) {
        FileEntry fe;
        fe.name = entry.path().filename().string();
        fe.is_directory = entry.is_directory();

        if (!fe.is_directory) {
            try {
                fe.size = entry.file_size();
            } catch (...) {
                fe.size = 0;
            }
            fe.extension = entry.path().extension().string();
            if (!fe.extension.empty() && fe.extension[0] == '.') {
                fe.extension = fe.extension.substr(1);
            }
        }

        entries_.push_back(fe);
    }

    return true;
}

bool FileManager::enter_selected() {
    if (entries_.empty() || selected_index_ < 0 || selected_index_ >= (int)entries_.size()) {
        return false;
    }

    const auto& entry = entries_[selected_index_];

    if (entry.is_directory) {
        std::string new_path = current_path_ + "/" + entry.name;
        return load_directory(new_path);
    }

    return true;
}

bool FileManager::go_up() {
    fs::path parent = fs::path(current_path_).parent_path();

    // Если родитель пустой или равен текущему пути — не выходим за пределы
    if (parent.empty() || parent == current_path_) {
        return false;
    }

    return load_directory(parent.string());
}

void FileManager::go_home() {
    std::string home = std::string(getenv("HOME"));
    load_directory(home);
}

bool FileManager::send_selected_file(const std::string& remote_user,
                                     const std::string& remote_ip,
                                     int remote_port,
                                     const std::string& remote_path) {
    if (entries_.empty() || selected_index_ < 0 || selected_index_ >= (int)entries_.size()) {
        return false;
    }

    const auto& entry = entries_[selected_index_];

    if (entry.is_directory) {
        std::cerr << "Cannot send a directory" << std::endl;
        return false;
    }

    std::string local_path = current_path_ + "/" + entry.name;
    std::string remote_dest = remote_user + "@" + remote_ip + ":" + remote_path + "/" + entry.name;

    transfer_in_progress_ = true;

    std::string cmd = "scp -P " + std::to_string(remote_port) + " " +
                      local_path + " " + remote_dest + " 2>&1";

    std::cout << "Uploading: " << entry.name << " to " << remote_ip << std::endl;

    int result = std::system(cmd.c_str());

    transfer_in_progress_ = false;

    return result == 0;
}

const std::string& FileManager::get_current_path() const {
    return current_path_;
}

const std::vector<FileEntry>& FileManager::get_entries() const {
    return entries_;
}

int FileManager::get_selected_index() const {
    return selected_index_;
}

void FileManager::set_selected_index(int index) {
    if (index >= 0 && index < (int)entries_.size()) {
        selected_index_ = index;
    }
}

bool FileManager::is_file_selected() const {
    return !entries_.empty() &&
           selected_index_ >= 0 &&
           selected_index_ < (int)entries_.size() &&
           !entries_[selected_index_].is_directory;
}

std::string FileManager::get_selected_name() const {
    if (entries_.empty() || selected_index_ < 0 || selected_index_ >= (int)entries_.size()) {
        return "";
    }
    return entries_[selected_index_].name;
}

void FileManager::reset_transfer_status() {
    transfer_in_progress_ = false;
}

void FileManager::update_scroll_animation() {
    scroll_counter_++;
    if (scroll_counter_ >= scroll_speed_) {
        scroll_counter_ = 0;

        if (selected_index_ >= 0 && selected_index_ < (int)entries_.size()) {
            const auto& entry = entries_[selected_index_];
            int name_len = entry.name.length();
            int max_len = 14;

            if (name_len > max_len) {
                scroll_offset_++;
                if (scroll_offset_ > name_len - max_len) {
                    scroll_offset_ = 0;
                }
            } else {
                scroll_offset_ = 0;
            }
        }
    }
}

std::string FileManager::get_scrolling_name(int index, int max_len) {
    if (index < 0 || index >= (int)entries_.size()) return "";

    const auto& entry = entries_[index];
    std::string name = entry.name;
    int name_len = name.length();

    if (name_len <= max_len) {
        return name;
    }

    if (index == selected_index_) {
        return name.substr(scroll_offset_, max_len);
    }

    return name.substr(0, max_len - 3) + "...";
}