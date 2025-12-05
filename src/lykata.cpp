#include <cstdio>
#include <filesystem>
#include <cstdarg>
#include <fstream>
#include <errno.h>
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include "lykata.hpp"
#include "utils.hpp"

namespace fs = std::filesystem;





Lykata::Lykata(const char* lykata_rootdir) {
    m_leaf_ctx = leaf_open("Lykata", 800, 600);

    ImGui::CreateContext();
    ImGuiIO& imgui_io = ImGui::GetIO();
    imgui_io.IniFilename = NULL;

    ImGui_ImplGlfw_InitForOpenGL(m_leaf_ctx->glfw_win, true);
    ImGui_ImplOpenGL3_Init("#version 430");

    m_rootdir = lykata_rootdir;

    if(!fs::exists(lykata_rootdir)) {
        // This should be checked if there is no permission to create directory
        // but i dont care right now.
        fs::create_directory(lykata_rootdir);
    }

    m_selected_project_index = -1;
    m_read_projects();
}

Lykata::~Lykata() {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    
    leaf_quit(m_leaf_ctx);
}


        

static char PROJECT_NAME_INPUT[64] = { 0 };
static char PROJECT_DESC_INPUT[512] = { 0 };
static char PROJECT_NOTE_TITLE_INPUT[256] = { 0 };
static char PROJECT_NOTE_DESC_INPUT[1024*2] = { 0 };
static int  PROJECT_NOTE_SEVERITY = 0;

void Lykata::m_read_projects() {

    size_t index = 0;
    for(const fs::directory_entry& ent : fs::directory_iterator(m_rootdir)) {
        Project& proj = m_projects.emplace_back();
        proj.read_proj(ent.path(), this);
    
        proj.index = index;
        index++;
    }

    m_selected_project_index = -1;
}
void Lykata::m_add_new_project() {

    const size_t project_name_len = strlen(PROJECT_NAME_INPUT);
    if(project_name_len == 0) {
        return;
    }


    const std::string proj_path
        = Utils::construct_path({ m_rootdir, PROJECT_NAME_INPUT });

    if(fs::exists(proj_path)) {
        this->logprint("Project with name \"%s\" already exists.", PROJECT_NAME_INPUT);
        memset(PROJECT_NAME_INPUT, 0, sizeof(PROJECT_NAME_INPUT));
        return;
    }


    
    fs::create_directory(proj_path);
    fs::create_directory(Utils::construct_path({ proj_path, "db" }));
    fs::create_directory(Utils::construct_path({ proj_path, "db", "images" }));

    std::ofstream general_info_json(Utils::construct_path({ proj_path, "general.json" }));
    if(!general_info_json.is_open()) {
        this->logprint("Failed to create file \"general.json\"");
        return;
    }

    std::ofstream project_notes_json(Utils::construct_path({ proj_path, "notes.json" }));
    if(!project_notes_json.is_open()) {
        general_info_json.close();
        this->logprint("Failed to create file \"notes.json\"");
        return;
    }


    std::string project_desc = "";
    const size_t project_raw_desc_len = strlen(PROJECT_DESC_INPUT);
    
    // Replace newline byte with literal '\n' for json.
    if(project_raw_desc_len > 0) {
        project_desc.reserve(project_raw_desc_len * 2);
        for(size_t i = 0; i < project_raw_desc_len; i++) {
            char ch = PROJECT_DESC_INPUT[i];
            if(ch != '\n') {
                project_desc.push_back(ch);
            }
            else {
                project_desc.append("\\n");
            }
        }
    }
   
    project_notes_json << "{}";
    general_info_json <<
        "{\n"
            "\"name\": \"" << PROJECT_NAME_INPUT << "\",\n"
            "\"desc\": \"" << project_desc << "\"\n"
        "}\n";


    project_notes_json.close();
    general_info_json.close();
    m_projects.clear();
    m_read_projects();
    

    for(size_t i = 0; i < m_projects.size(); i++) {
        Project& proj = m_projects[i];
        if(proj.name == PROJECT_NAME_INPUT) {
            m_selected_project_index = i;
        }
    }
    
    memset(PROJECT_NAME_INPUT, 0, sizeof(PROJECT_NAME_INPUT));
    memset(PROJECT_DESC_INPUT, 0, sizeof(PROJECT_DESC_INPUT));


}



void Lykata::m_update_projectlist_view() {

    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImVec2(400, m_framebuf_height));
    ImGui::Begin("Project List", NULL,
            ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize);


    if(ImGui::CollapsingHeader("New Project")) {
        ImGui::InputTextWithHint("##NEW_PROJECT_NAME", "Project name", 
                PROJECT_NAME_INPUT, sizeof(PROJECT_NAME_INPUT)-1);
        
        ImGui::SameLine();
        if(ImGui::Button("Create")) {
            m_add_new_project();
        }

        ImGui::InputTextMultiline("##NEW_PROJECT_DESC",
                PROJECT_DESC_INPUT, sizeof(PROJECT_DESC_INPUT)-1);
    }

    ImGui::Separator();


    for(size_t i = 0; i < m_projects.size(); i++) {
        Project& proj = m_projects[i];
        if(ImGui::Selectable(proj.name.c_str(), (int64_t)i == m_selected_project_index)) {
            for(Project& p : m_projects) {
                p.is_open = false;
            }
            proj.is_open = true;
            m_selected_project_index = i;
        }
    }
    ImGui::End();
};


void Lykata::m_update_project_view() {
    Project& proj = m_projects[m_selected_project_index];
    
    ImGui::SetNextWindowPos(ImVec2(400, 0));
    ImGui::SetNextWindowSize(ImVec2(m_framebuf_width - 400, m_framebuf_height - 10));
    ImGui::Begin("Project", NULL,
            ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize);


    ImGui::SetWindowFontScale(2.0);
    ImGui::Text(proj.name.c_str());
    ImGui::SetWindowFontScale(1.0);
    ImGui::Separator();
    
    ImGui::PushID(proj.index);
        
    if(ImGui::TreeNode("Settings")) {
        if(ImGui::TreeNode("Remove Project")) {

            constexpr int box_width = 800;
            constexpr int box_height = 120;
            ImGui::BeginChild("##REMOVE_PROJECT", ImVec2(box_width, box_height));
    
            ImGui::SetWindowFontScale(1.25);
            ImGui::TextColored(ImVec4(1.0, 0.4, 0.2, 1.0),
                    "|\n"
                    "|\n"
                    "`-> Removing project notes cannot be undone\n"
                    "    if you dont have backups.");

            ImGui::InvisibleButton("##SPACING", ImVec2(30, 30), 0);
            ImGui::SameLine();
            if(ImGui::SmallButton("Remove!")) {
                Utils::safely_remove_directory(this, proj.get_path());

                m_projects.clear();
                m_read_projects();

                m_selected_project_index = -1;


                ImGui::EndChild();
                ImGui::TreePop();
                ImGui::TreePop();
                ImGui::PopID();
                ImGui::End();
                return;
            }


            ImGui::EndChild();
            ImGui::TreePop();
        }
            
        ImGui::Checkbox("Read Only", &proj.read_only);
        
        ImGui::Separator();
        ImGui::TreePop();
    }
    if(!proj.desc.empty()) {
        if(ImGui::TreeNode("Description")) {
            ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), proj.desc.c_str());
            ImGui::Separator();
            ImGui::TreePop();
        }
    }
    if(ImGui::TreeNode("New note")) {
        constexpr int box_width = 800;
        constexpr int box_height = 180;
        ImGui::BeginChild("##LOG_TEXT", ImVec2(box_width, box_height));

        ImGui::InputTextWithHint("##NEW_PROJECT_NOTE", "Note title", 
                PROJECT_NOTE_TITLE_INPUT, sizeof(PROJECT_NOTE_TITLE_INPUT)-1);
        
        ImGui::InputTextMultiline("##NEW_PROJECT_NOTE_DESC",
                PROJECT_NOTE_DESC_INPUT, sizeof(PROJECT_NOTE_DESC_INPUT)-1);

        ImGui::SliderInt("##NOTE_SEVERITY", &PROJECT_NOTE_SEVERITY, 0, 100, "Severity: %i");

        if(ImGui::Button("Create")) {
            proj.create_note(
                    PROJECT_NOTE_TITLE_INPUT,
                    PROJECT_NOTE_DESC_INPUT,
                    PROJECT_NOTE_SEVERITY);
            memset(PROJECT_NOTE_TITLE_INPUT, 0, sizeof(PROJECT_NOTE_TITLE_INPUT));
            memset(PROJECT_NOTE_DESC_INPUT, 0, sizeof(PROJECT_NOTE_DESC_INPUT));
            PROJECT_NOTE_SEVERITY = 0;
        }
        ImGui::EndChild();
        ImGui::TreePop();
    }
    ImGui::Separator();
    ImGui::SetWindowFontScale(1.25);

    for(size_t i = 0; i < proj.notes.size(); i++) {
        Note& note = proj.notes[i];
        ImGui::PushID(i);

        if(!proj.read_only) {
            if(ImGui::Button("Remove")) {
                proj.remove_note(note);
        
                ImGui::PopID();
                break;
            }
            ImGui::SameLine();
        }
        ImGui::SetNextItemWidth(60);

        int note_old_severity = note.severity;
        if(ImGui::DragInt("##NOTE_SEVERITY",
                &note.severity,
                0.30f, 0, 100)) {
            if(proj.read_only) {
                note.severity = note_old_severity;
            }
        }

        ImGui::SameLine();
        if(ImGui::CollapsingHeader(note.title.c_str())) {

            if(proj.read_only) {
                ImGui::TextColored(ImVec4(0.9, 0.7, 0.65, 1.0),
                        note.desc.c_str());     
            }
            else {
                ImGui::InputTextMultiline("##DESC_EDIT", note.desc.data(), note.desc.capacity());
            }
            ImGui::Separator();

        }
        ImGui::PopID();
    }

    ImGui::PopID();
    ImGui::End();
}

void Lykata::m_update_log_view() {
    if(m_log.empty()) {
        return;
    }

    constexpr int box_width = 530;
    constexpr int box_height = 210;

    ImGui::SetNextWindowPos(ImVec2(
                m_framebuf_width / 2 - box_width / 2,
                m_framebuf_height / 2 - box_height / 2));
    ImGui::SetNextWindowSize(ImVec2(box_width, box_height));
    ImGui::Begin("Log", NULL,
            ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize);

    ImGui::BeginChild("##LOG_TEXT", ImVec2(box_width-15, box_height-40),
            ImGuiChildFlags_Borders);
    ImGui::TextColored(ImVec4(1.0, 0.8, 0.7, 1.0), m_log.c_str());
    ImGui::EndChild();

    if(ImGui::Button("Close")) {
        m_log.clear();
    }

    ImGui::End();
}


void Lykata::run() {

    //bool stfu = true;
    while(!glfwWindowShouldClose(m_leaf_ctx->glfw_win)) {
        glfwPollEvents();

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        m_update_projectlist_view();
        m_update_log_view();

        if(m_selected_project_index >= 0) {
            m_update_project_view();
        }
    

        //ImGui::ShowDemoWindow();


        ImGui::Render();
        glfwGetFramebufferSize(m_leaf_ctx->glfw_win, &m_framebuf_width, &m_framebuf_height);
        glViewport(0, 0, m_framebuf_width, m_framebuf_height);
        glClearColor(0.1, 0.09, 0.08, 1);
        glClear(GL_COLOR_BUFFER_BIT);

        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(m_leaf_ctx->glfw_win);

        ImGui_ImplGlfw_Sleep(10);
    }
}

        
void Lykata::logprint(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);

    char buffer[256] = { 0 };
    vsnprintf(buffer, sizeof(buffer)-1, fmt, args);
    printf("%s\n", buffer);
    m_log += buffer;
    m_log.push_back('\n');
    va_end(args);
}

