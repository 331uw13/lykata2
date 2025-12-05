#ifndef LYKATA_H
#define LYKATA_H

#include <string>
#include <vector>
#include <cstdint>

#include "leaf/leaf.h"
#include "project.hpp"


#define LYKATA_PATH_MAX 256




class Lykata {
    public:

        Lykata(const char* lykata_rootdir);
        ~Lykata();

        void run();
        void logprint(const char* fmt, ...);

        std::string get_rootdir() { return m_rootdir; }

    private:

        std::string m_rootdir;
        leaf_ctx_t* m_leaf_ctx;

        int m_framebuf_width;
        int m_framebuf_height;

        void m_read_projects();
        void m_add_new_project();
        void m_update_projectlist_view();
        void m_update_project_view();
        void m_update_log_view();

        int64_t m_selected_project_index;

        std::string m_log;
        std::vector<Project> m_projects;

};




#endif
