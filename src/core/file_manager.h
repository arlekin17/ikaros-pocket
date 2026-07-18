#ifndef FILE_MANAGER_H
#define FILE_MANAGER_H

#include <string>
#include <vector>

struct FileEntry {
    std::string name;
    bool is_directory;
    size_t size;
    std::string extension;
};

class FileManager {
public:
    FileManager();

    // ----- Навигация -----
    bool load_directory(const std::string& path);
    bool enter_selected();
    bool go_up();
    void go_home();

    // ----- Отправка файла (SCP) -----
    bool send_selected_file(const std::string& remote_user,
                            const std::string& remote_ip,
                            int remote_port,
                            const std::string& remote_path);

    // ----- Геттеры -----
    const std::string& get_current_path() const;
    const std::vector<FileEntry>& get_entries() const;
    int get_selected_index() const;
    void set_selected_index(int index);
    bool is_file_selected() const;
    std::string get_selected_name() const;
    void reset_transfer_status();

    // ----- Прокрутка длинных имён (ДОБАВЛЕНО!) -----
    void update_scroll_animation();
    std::string get_scrolling_name(int index, int max_len = 14);

private:
    std::string current_path_;
    std::vector<FileEntry> entries_;
    int selected_index_;
    bool transfer_in_progress_;

    // ----- Переменные для прокрутки (ДОБАВЛЕНО!) -----
    int scroll_offset_;
    int scroll_counter_;
    int scroll_speed_;
};

#endif