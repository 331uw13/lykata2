#include <fstream>
#include <cstdio>
#include <errno.h>

#include "lykata.hpp"
#include "project.hpp"
#include "utils.hpp"



void Project::read_proj(const std::string& path, Lykata* lykata) {
    m_path = path;

    errno = 0;
    m_general_json_path = Utils::construct_path({ path, "general.json" });
    std::fstream general_json_fs(m_general_json_path);
    if(!general_json_fs.is_open()) {
        lykata->logprint("Failed to open file \"%s\"\n while trying to read project \"%s\" | %s", 
                m_general_json_path.c_str(), path.c_str(), strerror(errno));
        return;
    }

    m_notes_json_path = Utils::construct_path({ path, "notes.json" });
    std::fstream notes_json_fs(m_notes_json_path);
    if(!notes_json_fs.is_open()) {
        general_json_fs.close();
        lykata->logprint("Failed to open file \"%s\"\n while trying to read project \"%s\" | %s", 
                m_notes_json_path.c_str(), path.c_str(), strerror(errno));
        return;
    }


    m_general_json = json::parse(general_json_fs);
    m_notes_json = json::parse(notes_json_fs);


    this->name = m_general_json["name"].template get<std::string>();
    this->desc = m_general_json["desc"].template get<std::string>();


    for(auto& [key, val] : m_notes_json.items()) {
        json j = val;
        Note& note = this->notes.emplace_back();
        note.title = key;
        note.desc = j["desc"].template get<std::string>();
        note.severity = j["severity"].template get<int>();
        note.desc.reserve(1024*2);
    }

    general_json_fs.close();
    notes_json_fs.close();
}

        
void Project::remove_note(const Note& note) {
    std::ofstream notes_file(m_notes_json_path, std::ios::trunc);
    m_notes_json.erase(note.title);

    notes_file.clear();
    notes_file.seekp(0, std::ios::beg);
    notes_file << m_notes_json.dump(4);
    notes_file.close();   

    for(size_t i = 0; i < this->notes.size(); i++) {
        if(this->notes[i].title == note.title) {
            this->notes.erase(this->notes.begin() + i);
        }
    }
}

void Project::update_note(const Note& note) {
}

void Project::create_note(const char* title, const char* desc, int severity) {
    const size_t title_len = strlen(title);
    const size_t desc_len = strlen(desc);

    Note& note = this->notes.emplace_back();
    note.title = title;
    note.desc = desc;
    note.severity = severity;

    this->save_note(note);
}

void Project::save_note(const Note& note) {
    std::fstream notes_file(m_notes_json_path);

    json new_data = json::parse("{}");
    new_data["desc"] = note.desc;
    new_data["severity"] = note.severity;

    m_notes_json[note.title] = new_data;

    notes_file.clear();
    notes_file.seekp(0, std::ios::beg);
    notes_file << m_notes_json.dump(4);

    notes_file.close();
}




