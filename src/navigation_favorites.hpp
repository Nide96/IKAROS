#pragma once
#include "navigation.hpp"
#include <filesystem>
#include <fstream>
#include <unordered_map>
#include <unistd.h>

namespace ik::nav {
// The launcher and the game share exact UTF-8 names, never transient atlas indices.
// Opening the list is read-only. Only a successful explicit edit replaces the file.
struct Favorites {
    std::vector<int> ids;
    std::filesystem::path file = "local/navigation-favorites.txt";

    bool contains(int id) const {
        return std::find(ids.begin(), ids.end(), id) != ids.end();
    }

    bool load() {
        std::error_code ec;
        if (!std::filesystem::exists(file, ec)) {
            if (ec)
                return false;
            ids.clear();
            return true;
        }
        if (!std::filesystem::is_regular_file(file, ec))
            return false;
        std::ifstream in(file);
        if (!in)
            return false;
        std::unordered_map<std::string_view, int> names;
        const auto &atlas = places();
        names.reserve(atlas.size());
        for (size_t i = 0; i < atlas.size(); ++i)
            names.emplace(atlas[i].name, int(i));
        std::vector<int> next;
        std::string line;
        while (std::getline(in, line)) {
            if (!line.empty() && line.back() == '\r')
                line.pop_back();
            auto it = names.find(line);
            if (it != names.end()) {
                next.push_back(it->second);
                names.erase(it);
            }
        }
        if (in.bad() || !in.eof())
            return false;
        ids.swap(next);
        return true;
    }

    bool toggle(int id) {
        if (size_t(id) >= places().size() || !load())
            return false;
        auto next = ids;
        if (!std::erase(next, id))
            next.push_back(id);
        std::error_code ec;
        if (file.has_parent_path())
            std::filesystem::create_directories(file.parent_path(), ec);
        if (ec)
            return false;
        auto tmp = file;
        tmp += "." + std::to_string(getpid()) + ".tmp";
        std::ofstream out(tmp);
        if (!out)
            return false;
        for (int item : next)
            out << places()[item].name << '\n';
        out.close();
        if (out) {
            std::filesystem::rename(tmp, file, ec);
            if (!ec) {
                ids.swap(next);
                return true;
            }
        }
        std::filesystem::remove(tmp, ec);
        return false;
    }
};
} // namespace ik::nav
