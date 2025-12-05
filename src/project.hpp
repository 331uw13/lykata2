#ifndef PROJECT_H
#define PROJECT_H

#include <vector>
#include <string>
#include <nlohmann/json.hpp>


using json = nlohmann::json;


class Lykata;


class Note {
    public:
        //size_t      index;
        std::string title;
        std::string desc;
        int         severity;
   
    private:
};


class Project {
    public:
        void read_proj(const std::string& path, Lykata* lykata);
        bool is_open { false };
        bool read_only { true };
        size_t index;

        void create_note(const char* title, const char* desc, int severity);
        void update_note(const Note& note);
        void save_note(const Note& note);
        void remove_note(const Note& note);

        std::string name;
        std::string desc;

        std::vector<Note> notes;


        std::string get_path() { return m_path; }

    private:

        std::string m_notes_json_path;
        std::string m_general_json_path;


        std::string m_path;
        json m_general_json;
        json m_notes_json;

};




#endif
