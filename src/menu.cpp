#include "menu.h"
#include "imgui.h"
#include <cstring>
#include <ctime>
#include <cstdio>
#include <cmath>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <random>
#include <algorithm>
#include <string>
#include <vector>

static std::string GenerateBuildId() {
    std::random_device device;
    std::mt19937 generator(device());
    std::uniform_int_distribution<unsigned int> distribution(0, 15);
    char build_id[9];
    static constexpr char HEX[] = "0123456789ABCDEF";
    for (size_t i = 0; i < 8; ++i) build_id[i] = HEX[distribution(generator)];
    build_id[8] = '\0';
    return build_id;
}

static void GetLiveTimeString(char* out, size_t out_size) {
    std::time_t now = std::time(nullptr);
    std::tm local_tm{};
    localtime_s(&local_tm, &now);
    std::strftime(out, out_size, "%H:%M:%S", &local_tm);
}

static float SmoothDamp(float current, float target, float speed, float dt) {
    return current + (target - current) * (1.0f - expf(-speed * dt));
}

// ---------------- Theme System ----------------
struct Theme {
    const char* name;
    ImVec4 accent;
    ImVec4 accent_hov;
    ImVec4 accent_dim;
    ImVec4 sidebar_sel_bg;
    ImVec4 sidebar_sel_text;
    ImVec4 child_border;
};

static const Theme g_themes[4] = {
    { "Violet",    ImVec4(0.42f, 0.20f, 0.98f, 1.00f), ImVec4(0.55f, 0.30f, 1.00f, 1.00f), ImVec4(0.26f, 0.11f, 0.66f, 0.85f),
                   ImVec4(0.18f, 0.10f, 0.32f, 0.90f), ImVec4(0.85f, 0.72f, 1.00f, 1.00f), ImVec4(0.42f, 0.20f, 0.98f, 0.45f) },
    { "Crimson",   ImVec4(0.90f, 0.15f, 0.25f, 1.00f), ImVec4(0.98f, 0.28f, 0.36f, 1.00f), ImVec4(0.42f, 0.08f, 0.14f, 0.85f),
                   ImVec4(0.30f, 0.08f, 0.10f, 0.90f), ImVec4(1.00f, 0.75f, 0.78f, 1.00f), ImVec4(0.90f, 0.15f, 0.25f, 0.45f) },
    { "Neon Cyan", ImVec4(0.10f, 0.75f, 0.95f, 1.00f), ImVec4(0.25f, 0.85f, 1.00f, 1.00f), ImVec4(0.06f, 0.30f, 0.45f, 0.85f),
                   ImVec4(0.05f, 0.22f, 0.30f, 0.90f), ImVec4(0.72f, 0.96f, 1.00f, 1.00f), ImVec4(0.10f, 0.75f, 0.95f, 0.45f) },
    { "Emerald",   ImVec4(0.12f, 0.80f, 0.45f, 1.00f), ImVec4(0.25f, 0.92f, 0.60f, 1.00f), ImVec4(0.06f, 0.35f, 0.20f, 0.85f),
                   ImVec4(0.05f, 0.25f, 0.14f, 0.90f), ImVec4(0.72f, 1.00f, 0.85f, 1.00f), ImVec4(0.12f, 0.80f, 0.45f, 0.45f) }
};
static int g_theme_idx = 0;

static ImVec4 Accent()          { return g_themes[g_theme_idx].accent; }
static ImVec4 AccentHov()       { return g_themes[g_theme_idx].accent_hov; }
static ImVec4 AccentDim()       { return g_themes[g_theme_idx].accent_dim; }
static ImVec4 SidebarSelBg()    { return g_themes[g_theme_idx].sidebar_sel_bg; }
static ImVec4 SidebarSelText()  { return g_themes[g_theme_idx].sidebar_sel_text; }
static ImVec4 ChildBorder()     { return g_themes[g_theme_idx].child_border; }

// ---------------- Base Palette ----------------
static const ImVec4 COL_BG_ROOT     = ImVec4(0.035f, 0.035f, 0.042f, 0.985f);
static const ImVec4 COL_BG_SIDE     = ImVec4(0.025f, 0.025f, 0.032f, 0.995f);
static const ImVec4 COL_BG_CARD     = ImVec4(0.062f, 0.062f, 0.075f, 0.96f);
static const ImVec4 COL_BG_ROW      = ImVec4(0.072f, 0.072f, 0.086f, 0.95f);
static const ImVec4 COL_BG_ROW_HOV  = ImVec4(0.098f, 0.098f, 0.118f, 0.98f);
static const ImVec4 COL_BG_DISABLED = ImVec4(0.050f, 0.050f, 0.060f, 0.75f);
static const ImVec4 COL_TEXT        = ImVec4(0.90f, 0.90f, 0.94f, 1.00f);
static const ImVec4 COL_TEXT_HDR    = ImVec4(0.94f, 0.94f, 0.98f, 1.00f);
static const ImVec4 COL_TEXT_DIM    = ImVec4(0.42f, 0.42f, 0.50f, 1.00f);
static const ImVec4 COL_SEP         = ImVec4(0.11f, 0.11f, 0.14f, 0.80f);

struct EspRowState {
    bool visible_check = false;
    bool box = true;
    bool health_bar = true;
    bool health_text = true;
    bool armor_text = true;
    bool skeleton = true;
    bool chams = true;
    bool name = true;
    bool weapon = true;
    bool distance = true;
    bool knocked_status = true;
    bool backplate = true;
};

struct ObjectRowState {
    bool drones = true, drones_box = true, drones_name = true, drones_dist = true;
    bool probes = true, probes_box = true, probes_name = true, probes_type = true;
    bool defuser = true, defuser_box = true, defuser_name = true, defuser_dist = true;
    bool bombs = true, bombs_box = true, bombs_name = true, bombs_timer = true;
    bool claymores = true, claymores_box = true, claymores_name = true;
    bool barbed_wire = true, barbed_box = true;
    bool mute_jammer = true, jammer_box = true;
};

struct ConfigState {
    EspRowState enemy_state, ally_state;
    bool enemy_enable = true, ally_enable = false;
    bool streamproof = false;
    ObjectRowState obj_state;

    bool aim_enable = true;
    char aim_key[24] = "Right Mouse";
    bool aim_visible_check = false;
    bool aim_team_check = true;
    bool aim_prediction = true;
    int aim_bone = 0;
    bool draw_fov = true;
    bool fov_fill = false;
    bool fov_outline = true;
    int fov_opacity = 35;
    int fov_px = 84, aim_smooth = 1, aim_max_dist = 1500;
    int fov_gradient_preset = 0;
    int theme_idx = 0;
};

static ConfigState g_cfg;
static int g_active_subpanel = -1;
static int g_active_subpanel_side = 0;
static int g_fov_gradient_preset = 0;
static const std::string g_build_id = GenerateBuildId();
static std::vector<std::string> g_config_files;
static std::string g_selected_config = "default";
static std::string g_default_config = "default";
static std::string g_config_status;
static bool g_config_initialized = false;

bool IsStreamproofEnabled() { return g_cfg.streamproof; }
void SetStreamproofEnabled(bool enabled) { g_cfg.streamproof = enabled; }

// Smooth animation state
static float g_menu_open_alpha = 0.0f;
static float g_page_fade = 1.0f;
static int   g_last_page_key = -1;
static float g_anim_fov_radius = 0.0f;
static float g_anim_indicator_y = 0.0f;
static bool  g_anim_indicator_init = false;
static float g_visuals_expand_t = 0.0f;
static float g_fov_spin_time = 0.0f;
static float g_subpanel_alpha = 0.0f;

// Extra working states
static bool g_misc_sprint = true, g_misc_bhop = false, g_misc_noflash = true, g_misc_autoreload = true;
static bool g_cam_enable = false, g_cam_lock = true;
static int  g_cam_speed = 5, g_cam_fov = 90;
static bool g_ui_anim = true, g_ui_tooltips = true;
static float g_ui_scale = 1.0f;

// ---------------- Obfuscated Config Save / Load ----------------
static const unsigned char CONFIG_MAGIC[4] = { 0x52, 0x36, 0x43, 0x46 };
static const unsigned char CONFIG_XOR_KEY = 0x5A;

static bool SaveConfigToFile(const char* path, const ConfigState& cfg) {
    std::string raw; char line[256];
    auto ab = [&](const char* n, bool v) { snprintf(line, sizeof(line), "%s=%d\n", n, v ? 1 : 0); raw += line; };
    auto ai = [&](const char* n, int v)  { snprintf(line, sizeof(line), "%s=%d\n", n, v); raw += line; };
    auto as = [&](const char* n, const char* v) { snprintf(line, sizeof(line), "%s=%s\n", n, v); raw += line; };

    ab("enemy_enable", cfg.enemy_enable);
    ab("ally_enable", cfg.ally_enable);
    ab("streamproof", cfg.streamproof);
    ab("aim_enable", cfg.aim_enable);
    as("aim_key", cfg.aim_key);
    ab("aim_visible", cfg.aim_visible_check);
    ab("aim_team", cfg.aim_team_check);
    ab("aim_pred", cfg.aim_prediction);
    ai("aim_bone", cfg.aim_bone);
    ab("draw_fov", cfg.draw_fov);
    ab("fov_fill", cfg.fov_fill);
    ab("fov_outline", cfg.fov_outline);
    ai("fov_opacity", cfg.fov_opacity);
    ai("fov_px", cfg.fov_px);
    ai("aim_smooth", cfg.aim_smooth);
    ai("aim_max_dist", cfg.aim_max_dist);
    ai("fov_gradient", cfg.fov_gradient_preset);
    ai("theme_idx", cfg.theme_idx);

    std::vector<unsigned char> out;
    out.insert(out.end(), CONFIG_MAGIC, CONFIG_MAGIC + 4);
    for (char c : raw) out.push_back(static_cast<unsigned char>(c) ^ CONFIG_XOR_KEY);

    FILE* f = nullptr;
    if (fopen_s(&f, path, "wb") != 0 || !f) return false;
    bool ok = fwrite(out.data(), 1, out.size(), f) == out.size();
    if (fclose(f) != 0) ok = false;
    return ok;
}

static bool LoadConfigFromFile(const char* path, ConfigState& cfg) {
    FILE* f = nullptr;
    if (fopen_s(&f, path, "rb") != 0 || !f) return false;
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
    if (sz < 4) { fclose(f); return false; }
    std::vector<unsigned char> data(sz);
    size_t rd = fread(data.data(), 1, static_cast<size_t>(sz), f);
    fclose(f);
    if (rd != static_cast<size_t>(sz)) return false;
    if (memcmp(data.data(), CONFIG_MAGIC, 4) != 0) return false;

    std::string raw;
    for (long i = 4; i < sz; ++i) raw.push_back(static_cast<char>(data[i] ^ CONFIG_XOR_KEY));
    size_t pos = 0;
    while (pos < raw.size()) {
        size_t nl = raw.find('\n', pos);
        if (nl == std::string::npos) nl = raw.size();
        std::string line = raw.substr(pos, nl - pos);
        pos = nl + 1;
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string k = line.substr(0, eq);
        std::string v = line.substr(eq + 1);
        if (k == "enemy_enable") cfg.enemy_enable = (v == "1");
        else if (k == "ally_enable") cfg.ally_enable = (v == "1");
        else if (k == "streamproof") cfg.streamproof = (v == "1");
        else if (k == "aim_enable") cfg.aim_enable = (v == "1");
        else if (k == "aim_key") strncpy_s(cfg.aim_key, sizeof(cfg.aim_key), v.c_str(), _TRUNCATE);
        else if (k == "aim_visible") cfg.aim_visible_check = (v == "1");
        else if (k == "aim_team") cfg.aim_team_check = (v == "1");
        else if (k == "aim_pred") cfg.aim_prediction = (v == "1");
        else if (k == "aim_bone") cfg.aim_bone = atoi(v.c_str());
        else if (k == "draw_fov") cfg.draw_fov = (v == "1");
        else if (k == "fov_fill") cfg.fov_fill = (v == "1");
        else if (k == "fov_outline") cfg.fov_outline = (v == "1");
        else if (k == "fov_opacity") cfg.fov_opacity = atoi(v.c_str());
        else if (k == "fov_px") cfg.fov_px = atoi(v.c_str());
        else if (k == "aim_smooth") cfg.aim_smooth = atoi(v.c_str());
        else if (k == "aim_max_dist") cfg.aim_max_dist = atoi(v.c_str());
        else if (k == "fov_gradient") cfg.fov_gradient_preset = atoi(v.c_str());
        else if (k == "theme_idx") cfg.theme_idx = atoi(v.c_str());
    }
    return true;
}

static bool IsValidConfigName(const std::string& name) {
    if (name.empty() || name.size() > 63) return false;
    for (unsigned char c : name)
        if (!std::isalnum(c) && c != '_' && c != '-' && c != ' ') return false;
    return true;
}

static bool RefreshConfigFiles() {
    g_config_files.clear();
    std::error_code error;
    std::filesystem::directory_iterator entry(".", error);
    const std::filesystem::directory_iterator end;
    if (error) { g_config_status = "Failed to list config files."; return false; }
    for (; entry != end; entry.increment(error)) {
        if (error) { g_config_status = "Failed to list config files."; return false; }
        if (entry->path().extension() == ".config") {
            std::error_code fe;
            if (!entry->is_regular_file(fe)) { if (fe) { g_config_status = "Failed to inspect a config file."; return false; } }
            else {
                std::string name = entry->path().stem().string();
                if (IsValidConfigName(name)) g_config_files.push_back(name);
            }
        }
    }
    if (error) { g_config_status = "Failed to list config files."; return false; }
    std::sort(g_config_files.begin(), g_config_files.end());
    return true;
}

static bool SaveDefaultConfigName(const std::string& name) {
    if (!IsValidConfigName(name)) return false;
    FILE* f = nullptr;
    if (fopen_s(&f, "default_config.txt", "wb") != 0 || !f) return false;
    std::string contents = name + "\n";
    bool ok = fwrite(contents.data(), 1, contents.size(), f) == contents.size();
    if (fclose(f) != 0) ok = false;
    return ok;
}

static bool ReadDefaultConfigName(std::string& name, bool& exists) {
    std::error_code error;
    exists = std::filesystem::exists("default_config.txt", error);
    if (error) { g_config_status = "Failed to check the default config setting."; return false; }
    if (!exists) return true;
    std::ifstream file("default_config.txt");
    if (!file || !std::getline(file, name) || !IsValidConfigName(name)) {
        g_config_status = "The default config setting is invalid."; return false;
    }
    return true;
}

static void InitializeConfig() {
    if (!RefreshConfigFiles()) return;
    if (std::find(g_config_files.begin(), g_config_files.end(), "default") == g_config_files.end()) {
        if (!SaveConfigToFile("default.config", g_cfg)) { g_config_status = "Failed to create default.config."; return; }
        if (!RefreshConfigFiles()) return;
    }
    std::string stored_default; bool default_setting_exists = false;
    bool valid = ReadDefaultConfigName(stored_default, default_setting_exists);
    bool stored_exists = valid && std::find(g_config_files.begin(), g_config_files.end(), stored_default) != g_config_files.end();
    if (stored_exists) g_selected_config = stored_default;
    else {
        std::vector<std::string> custom;
        for (const auto& n : g_config_files) if (n != "default") custom.push_back(n);
        g_selected_config = custom.size() == 1 ? custom.front() : "default";
    }
    std::string path = g_selected_config + ".config";
    bool failed = false;
    if (!LoadConfigFromFile(path.c_str(), g_cfg)) {
        failed = true;
        if (g_selected_config != "default" && LoadConfigFromFile("default.config", g_cfg)) {
            g_selected_config = "default";
            g_config_status = "Failed to load " + path + "; loaded default.config.";
        } else { g_config_status = "Failed to load " + path + "."; return; }
    } else g_config_status = "Loaded " + path + ".";
    g_fov_gradient_preset = g_cfg.fov_gradient_preset;
    g_theme_idx = g_cfg.theme_idx;
    g_default_config = g_selected_config;
}

// ---------------- Gradient Helper ----------------
static ImU32 FovGradientColor(float t, int preset, float alpha = 0.95f) {
    float r, g, b;
    float a = t * 6.28318f + g_fov_spin_time;
    switch (preset) {
    case 1: r = 0.20f + 0.20f * sinf(a); g = 0.70f + 0.25f * sinf(a + 1.5f); b = 0.98f; break;
    case 2: r = 0.95f; g = 0.45f + 0.30f * sinf(a); b = 0.50f + 0.45f * sinf(a + 2.0f); break;
    case 3: r = 0.90f + 0.10f * sinf(a); g = 0.15f + 0.20f * sinf(a + 2.094f); b = 0.30f + 0.25f * sinf(a + 4.0f); break;
    default: r = 0.55f + 0.40f * sinf(a); g = 0.25f + 0.20f * sinf(a + 2.094f); b = 0.98f; break;
    }
    return ImGui::ColorConvertFloat4ToU32(ImVec4(r, g, b, alpha));
}

// ---------------- Icons ----------------
enum SidebarIcon {
    ICON_VISUALS = 0, ICON_PLAYERS, ICON_OBJECTS, ICON_AIMBOT,
    ICON_MISC, ICON_FREECAM, ICON_SETTINGS
};

static void DrawSidebarIcon(ImDrawList* dl, ImVec2 center, SidebarIcon icon, ImU32 col) {
    float cx = center.x, cy = center.y;
    switch (icon) {
    case ICON_VISUALS:
        dl->PathArcTo(ImVec2(cx, cy + 6.0f), 12.0f, -2.6f, -0.55f, 12); dl->PathStroke(col, 0, 1.4f);
        dl->PathArcTo(ImVec2(cx, cy - 6.0f), 12.0f, 0.55f, 2.6f, 12); dl->PathStroke(col, 0, 1.4f);
        dl->AddCircleFilled(ImVec2(cx, cy), 2.2f, col, 12);
        break;
    case ICON_PLAYERS:
        dl->AddCircleFilled(ImVec2(cx, cy - 3.0f), 3.0f, col, 14);
        dl->PathArcTo(ImVec2(cx, cy + 7.5f), 6.0f, 3.14159f, 6.28318f, 12); dl->PathFillConvex(col);
        break;
    case ICON_OBJECTS: {
        ImVec2 p0(cx, cy - 6), p1(cx + 6, cy - 2.5f), p2(cx + 6, cy + 3.5f),
              p3(cx, cy + 7), p4(cx - 6, cy + 3.5f), p5(cx - 6, cy - 2.5f);
        dl->AddLine(p0, p1, col, 1.4f); dl->AddLine(p1, p2, col, 1.4f);
        dl->AddLine(p2, p3, col, 1.4f); dl->AddLine(p3, p4, col, 1.4f);
        dl->AddLine(p4, p5, col, 1.4f); dl->AddLine(p5, p0, col, 1.4f);
        dl->AddLine(ImVec2(cx, cy), p1, col, 1.2f);
        dl->AddLine(ImVec2(cx, cy), p4, col, 1.2f);
        dl->AddLine(ImVec2(cx, cy), p0, col, 1.2f);
        break;
    }
    case ICON_AIMBOT:
        dl->AddCircle(ImVec2(cx, cy), 5.5f, col, 16, 1.4f);
        dl->AddLine(ImVec2(cx - 8, cy), ImVec2(cx - 3, cy), col, 1.4f);
        dl->AddLine(ImVec2(cx + 3, cy), ImVec2(cx + 8, cy), col, 1.4f);
        dl->AddLine(ImVec2(cx, cy - 8), ImVec2(cx, cy - 3), col, 1.4f);
        dl->AddLine(ImVec2(cx, cy + 3), ImVec2(cx, cy + 8), col, 1.4f);
        break;
    case ICON_MISC:
        dl->AddLine(ImVec2(cx - 7, cy - 4), ImVec2(cx + 7, cy - 4), col, 1.4f);
        dl->AddCircleFilled(ImVec2(cx - 2, cy - 4), 2.0f, col);
        dl->AddLine(ImVec2(cx - 7, cy + 3), ImVec2(cx + 7, cy + 3), col, 1.4f);
        dl->AddCircleFilled(ImVec2(cx + 3, cy + 3), 2.0f, col);
        break;
    case ICON_FREECAM:
        dl->AddRect(ImVec2(cx - 7, cy - 4), ImVec2(cx + 7, cy + 5), col, 2.0f, 0, 1.4f);
        dl->AddCircle(ImVec2(cx, cy + 0.5f), 2.6f, col, 14, 1.4f);
        dl->AddLine(ImVec2(cx - 3, cy - 6), ImVec2(cx + 3, cy - 6), col, 1.4f);
        break;
    case ICON_SETTINGS:
        dl->AddCircle(ImVec2(cx, cy), 4.5f, col, 16, 1.4f);
        dl->AddCircleFilled(ImVec2(cx, cy), 1.5f, col);
        for (int i = 0; i < 8; ++i) {
            float a = i * 0.785398f;
            dl->AddLine(ImVec2(cx + cosf(a) * 5.0f, cy + sinf(a) * 5.0f),
                        ImVec2(cx + cosf(a) * 7.2f, cy + sinf(a) * 7.2f), col, 1.5f);
        }
        break;
    }
}

// ---------------- Sidebar Row (themed colors) ----------------
static bool SidebarRow(const char* label, SidebarIcon icon, bool selected,
                       float* indicator_y_out, bool is_sub = false) {
    ImGui::PushID(label);
    float width = ImGui::GetContentRegionAvail().x;
    float height = is_sub ? 30.0f : 36.0f;
    ImVec2 p = ImGui::GetCursorScreenPos();

    ImGui::InvisibleButton("##nav", ImVec2(width, height));
    bool clicked = ImGui::IsItemClicked();
    bool hovered = ImGui::IsItemHovered();

    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 r_max = ImVec2(p.x + width, p.y + height);
    if (selected && indicator_y_out) *indicator_y_out = p.y;

    if (hovered && !selected)
        dl->AddRectFilled(p, r_max, ImGui::ColorConvertFloat4ToU32(ImVec4(1, 1, 1, 0.04f)), 5.0f);

    float icon_x = p.x + (is_sub ? 22.0f : 16.0f) + 8.0f;
    float text_x = icon_x + 18.0f;
    ImU32 icon_col = selected ? ImGui::ColorConvertFloat4ToU32(SidebarSelText())
                              : ImGui::GetColorU32(ImVec4(0.55f, 0.55f, 0.65f, 1.0f));
    ImU32 txt_col  = selected ? ImGui::ColorConvertFloat4ToU32(SidebarSelText())
                              : ImGui::GetColorU32(COL_TEXT_DIM);

    DrawSidebarIcon(dl, ImVec2(icon_x, p.y + height * 0.5f), icon, icon_col);
    dl->AddText(ImVec2(text_x, p.y + (is_sub ? 6.0f : 9.0f)), txt_col, label);

    ImGui::PopID();
    return clicked;
}

// ---------------- Card Option Row ----------------
static void CardOptionRow(const char* label, bool* v, bool parent_enabled,
                          bool has_arrow, int option_idx, int side) {
    ImGui::PushID(label);
    float avail = ImGui::GetContentRegionAvail().x;
    float row_h = 44.0f;
    ImVec2 p = ImGui::GetCursorScreenPos();

    ImGui::InvisibleButton("##crow", ImVec2(avail, row_h));
    bool row_clicked = ImGui::IsItemClicked() && parent_enabled;
    bool hovered = ImGui::IsItemHovered() && parent_enabled;
    ImVec2 mouse = ImGui::GetIO().MousePos;
    bool in_arrow = has_arrow && (mouse.x >= p.x + avail - 44.0f && mouse.x <= p.x + avail);

    if (row_clicked) {
        if (in_arrow && has_arrow && option_idx >= 0) {
            if (g_active_subpanel == option_idx && g_active_subpanel_side == side) g_active_subpanel = -1;
            else { g_active_subpanel = option_idx; g_active_subpanel_side = side; }
        } else *v = !*v;
    }

    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 r_max = ImVec2(p.x + avail, p.y + row_h);
    ImU32 bg = !parent_enabled
        ? ImGui::ColorConvertFloat4ToU32(COL_BG_DISABLED)
        : (hovered ? ImGui::ColorConvertFloat4ToU32(COL_BG_ROW_HOV) : ImGui::ColorConvertFloat4ToU32(COL_BG_ROW));
    dl->AddRectFilled(p, r_max, bg, 6.0f);

    float cs = 18.0f;
    ImVec2 cb_min = ImVec2(p.x + 14.0f, p.y + (row_h - cs) * 0.5f);
    ImVec2 cb_max = ImVec2(cb_min.x + cs, cb_min.y + cs);
    bool checked = *v && parent_enabled;
    dl->AddRectFilled(cb_min, cb_max,
        checked ? ImGui::ColorConvertFloat4ToU32(Accent()) : ImGui::ColorConvertFloat4ToU32(ImVec4(0.08f, 0.08f, 0.10f, 1.0f)), 4.0f);
    dl->AddRect(cb_min, cb_max, ImGui::ColorConvertFloat4ToU32(ImVec4(0.16f, 0.16f, 0.20f, 1.0f)), 4.0f);

    if (checked) {
        dl->AddLine(ImVec2(cb_min.x + 4.0f, cb_min.y + 9.0f), ImVec2(cb_min.x + 7.5f, cb_min.y + 13.0f), IM_COL32(255,255,255,255), 2.0f);
        dl->AddLine(ImVec2(cb_min.x + 7.5f, cb_min.y + 13.0f), ImVec2(cb_min.x + 14.0f, cb_min.y + 5.0f), IM_COL32(255,255,255,255), 2.0f);
    }

    ImU32 lbl_col = parent_enabled
        ? ImGui::GetColorU32(*v ? COL_TEXT : COL_TEXT_DIM)
        : ImGui::GetColorU32(ImVec4(0.30f, 0.30f, 0.36f, 1.0f));
    dl->AddText(ImVec2(cb_max.x + 14.0f, p.y + 13.0f), lbl_col, label);

    if (has_arrow) {
        ImVec2 ar = ImVec2(r_max.x - 20.0f, p.y + row_h * 0.5f);
        bool active = (g_active_subpanel == option_idx && g_active_subpanel_side == side);
        ImU32 ac = active ? ImGui::ColorConvertFloat4ToU32(Accent()) : ImGui::GetColorU32(ImVec4(0.55f, 0.55f, 0.65f, 1.0f));
        dl->AddLine(ImVec2(ar.x - 3, ar.y - 5), ImVec2(ar.x + 2, ar.y), ac, 1.6f);
        dl->AddLine(ImVec2(ar.x + 2, ar.y), ImVec2(ar.x - 3, ar.y + 5), ac, 1.6f);
    }
    ImGui::PopID();
}

static void AimKeyPillRow(const char* label, bool enabled, char* key_buf, size_t key_size) {
    ImGui::PushID(label);
    float avail = ImGui::GetContentRegionAvail().x;
    float row_h = 46.0f;
    ImVec2 p = ImGui::GetCursorScreenPos();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 r_max = ImVec2(p.x + avail, p.y + row_h);

    ImU32 bg = enabled ? ImGui::ColorConvertFloat4ToU32(COL_BG_ROW) : ImGui::ColorConvertFloat4ToU32(COL_BG_DISABLED);
    dl->AddRectFilled(p, r_max, bg, 6.0f);

    ImVec2 c = ImVec2(p.x + 26.0f, p.y + row_h * 0.5f);
    ImU32 ic = enabled ? IM_COL32(200, 200, 210, 255) : IM_COL32(100, 100, 110, 255);
    dl->AddCircle(c, 6.5f, ic, 16, 1.4f);
    dl->AddCircleFilled(c, 2.0f, ic);
    dl->AddText(ImVec2(p.x + 50.0f, p.y + 14.0f),
        enabled ? ImGui::GetColorU32(COL_TEXT) : ImGui::GetColorU32(COL_TEXT_DIM), label);

    const char* key_options[] = {
        "Left Mouse", "Right Mouse", "Middle Mouse", "Mouse 4", "Mouse 5",
        "Shift", "Ctrl", "Alt", "Space", "E", "Q", "F", "C", "V", "X", "Z"
    };
    int current_idx = 1;
    for (int i = 0; i < IM_ARRAYSIZE(key_options); ++i)
        if (strcmp(key_buf, key_options[i]) == 0) { current_idx = i; break; }

    float combo_w = 122.0f;
    ImGui::SetCursorScreenPos(ImVec2(r_max.x - combo_w - 10.0f, p.y + 9.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.10f, 0.10f, 0.13f, 0.90f));
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.10f, 0.10f, 0.13f, 0.90f));
    ImGui::SetNextItemWidth(combo_w);
    if (ImGui::Combo("##keycombo", &current_idx, key_options, IM_ARRAYSIZE(key_options)))
        strncpy_s(key_buf, key_size, key_options[current_idx], _TRUNCATE);
    ImGui::PopStyleColor(2);
    ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + row_h + 4.0f));
    ImGui::PopID();
}

static void AimSliderRow(const char* label, int* v, int min, int max, const char* fmt) {
    ImGui::PushID(label);
    float avail = ImGui::GetContentRegionAvail().x;
    ImGui::TextDisabled("%s", label);
    ImGui::Spacing();
    char val_buf[32]; snprintf(val_buf, sizeof(val_buf), fmt, *v);
    ImVec2 p = ImGui::GetCursorScreenPos();
    ImVec2 val_size = ImGui::CalcTextSize(val_buf);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddText(ImVec2(p.x + avail - val_size.x, p.y - 22.0f), ImGui::GetColorU32(COL_TEXT), val_buf);

    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.10f, 0.10f, 0.13f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_SliderGrab, Accent());
    ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, AccentHov());
    ImGui::SetNextItemWidth(-1.0f);
    ImGui::SliderInt("##sl", v, min, max, "", ImGuiSliderFlags_AlwaysClamp);
    ImGui::PopStyleColor(3);
    ImGui::Spacing(); ImGui::Spacing();
    ImGui::PopID();
}

static void FovGradientColorRow() {
    const float avail = ImGui::GetContentRegionAvail().x;
    ImGui::TextDisabled("FOV Gradient");
    ImGui::SameLine();
    const char* names[] = { "Rainbow", "Neon", "Sunset", "Crimson" };
    const float preview_w = 110.0f;
    ImVec2 p = ImVec2(ImGui::GetCursorScreenPos().x + avail - preview_w, ImGui::GetCursorScreenPos().y - 2.0f);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    for (int i = 0; i < 24; ++i) {
        float t0 = (float)i / 24, t1 = (float)(i + 1) / 24;
        ImU32 c0 = FovGradientColor(t0, g_fov_gradient_preset);
        ImU32 c1 = FovGradientColor(t1, g_fov_gradient_preset);
        dl->AddRectFilledMultiColor(ImVec2(p.x + preview_w * t0, p.y + 2.0f),
                                    ImVec2(p.x + preview_w * t1, p.y + 20.0f), c0, c1, c1, c0);
    }
    dl->AddRect(ImVec2(p.x, p.y + 2.0f), ImVec2(p.x + preview_w, p.y + 20.0f), ImGui::GetColorU32(COL_SEP), 4.0f);
    ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + 2.0f));
    if (ImGui::InvisibleButton("##fov_grad_btn", ImVec2(preview_w, 18.0f)))
        g_fov_gradient_preset = (g_fov_gradient_preset + 1) % 4;
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("Gradient: %s (click to cycle)", names[g_fov_gradient_preset]);
}

// ---------------- Attached Sub-Panel (matches menu row style) ----------------
static void RenderAttachedPanel(int option_idx, int side, ImVec2 anchor_pos, ImVec2 anchor_size, float dt) {
    ImGuiIO& io = ImGui::GetIO();
    const float pad = 8.0f;
    const float panel_w = (side == 2) ? 230.0f : 240.0f;
    const float panel_h = (side == 2) ? 190.0f : 230.0f;

    // Place beside menu if space, otherwise inside right edge
    float x = anchor_pos.x + anchor_size.x + pad;
    float max_x = anchor_pos.x + anchor_size.x - panel_w - 12.0f;
    if (x + panel_w > io.DisplaySize.x - 8.0f || x > anchor_pos.x + anchor_size.x - 40.0f)
        x = std::max(anchor_pos.x + 12.0f, std::min(max_x, io.DisplaySize.x - panel_w - 8.0f));
    float y = anchor_pos.y + 48.0f;
    y = std::min(y, io.DisplaySize.y - panel_h - 12.0f);

    ImGui::SetNextWindowPos(ImVec2(x, y), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(panel_w, panel_h), ImGuiCond_Always);

    g_subpanel_alpha = SmoothDamp(g_subpanel_alpha, 1.0f, 14.0f, dt);
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, g_subpanel_alpha);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 8.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12.0f, 10.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(6.0f, 6.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(6.0f, 4.0f));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.045f, 0.045f, 0.055f, 0.99f));
    ImGui::PushStyleColor(ImGuiCol_Border, ChildBorder());

    bool open = true;
    if (ImGui::Begin("##attached_subpanel", &open,
        ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoScrollbar)) {

        // Side-specific header & matching option rows
        if (side == 2) {
            static bool sticky = true, smoothing = true, fov_fill = false;
            static int strength = 75;
            CardOptionRow("Sticky Target", &sticky, true, false, -1, 2);
            AimSliderRow("Strength", &strength, 0, 100, "%d");
            CardOptionRow("Smoothing", &smoothing, true, false, -1, 2);
            CardOptionRow("FOV Fill", &fov_fill, true, false, -1, 2);
        } else if (side == 3) {
            static bool show_dist = true, show_icon = true, through_walls = true;
            CardOptionRow("Show Distance", &show_dist, true, false, -1, 3);
            CardOptionRow("Show Icon", &show_icon, true, false, -1, 3);
            CardOptionRow("Through Walls", &through_walls, true, false, -1, 3);
        } else if (side == 4) {
            static bool show_status = true, scale_enabled = true;
            static int amount = 10;
            CardOptionRow("Show Status", &show_status, true, false, -1, 4);
            AimSliderRow("Amount", &amount, 1, 20, "%d");
            CardOptionRow("Scale UI", &scale_enabled, true, false, -1, 4);
        } else if (side == 5) {
            static bool lock = true, smooth = true;
            static int speed = 10;
            CardOptionRow("Lock Position", &lock, true, false, -1, 5);
            AimSliderRow("Speed", &speed, 1, 50, "%d");
            CardOptionRow("Smooth", &smooth, true, false, -1, 5);
        } else {
            static bool fill = false, outline = true, through_walls = true;
            static int brightness = 45;
            const char* type_items[] = { "Normal", "Corner", "Filled", "3D" };
            static int type_idx = 0;
            ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.10f, 0.10f, 0.125f, 1.0f));
            ImGui::SetNextItemWidth(-1.0f);
            ImGui::Combo("##sub_type", &type_idx, type_items, IM_ARRAYSIZE(type_items));
            ImGui::PopStyleColor();
            CardOptionRow("Fill Box", &fill, true, false, -1, side);
            CardOptionRow("Outline", &outline, true, false, -1, side);
            AimSliderRow("Brightness", &brightness, 0, 100, "%d");
            CardOptionRow("Through Walls", &through_walls, true, false, -1, side);
        }
    }
    ImGui::End();
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(6);
    if (!open) g_active_subpanel = -1;
}

// ---------------- Players ESP Column ----------------
static void RenderPlayerEspColumn(const char* title, const char* child_id, float col_w,
                                  bool* master_enable, EspRowState& st, int side) {
    ImGui::TextDisabled("%s", title);
    ImGui::Spacing();
    ImGui::PushStyleColor(ImGuiCol_ChildBg, COL_BG_CARD);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 8.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f, 12.0f));
    ImGui::BeginChild(child_id, ImVec2(col_w, 430.0f), true, ImGuiWindowFlags_NoScrollbar);

    CardOptionRow("Enable ESP", master_enable, true, false, -1, side);
    bool en = *master_enable;
    ImGui::Spacing();
    CardOptionRow("Visible Check", &st.visible_check, en, true, 100 + side * 20 + 0, side);
    CardOptionRow("Box",           &st.box,           en, true, 100 + side * 20 + 1, side);
    CardOptionRow("Health Bar",    &st.health_bar,    en, false, -1, side);
    CardOptionRow("Health Text",   &st.health_text,   en, true, 100 + side * 20 + 3, side);
    CardOptionRow("Armor Text",    &st.armor_text,    en, true, 100 + side * 20 + 4, side);
    CardOptionRow("Skeleton",      &st.skeleton,      en, true, 100 + side * 20 + 5, side);
    CardOptionRow("Chams",         &st.chams,         en, true, 100 + side * 20 + 6, side);
    CardOptionRow("Name",          &st.name,          en, true, 100 + side * 20 + 7, side);
    CardOptionRow("Weapon",        &st.weapon,        en, true, 100 + side * 20 + 8, side);
    CardOptionRow("Distance",      &st.distance,      en, true, 100 + side * 20 + 9, side);
    CardOptionRow("Knocked Status",&st.knocked_status,en, true, 100 + side * 20 + 10, side);
    CardOptionRow("Backplate",     &st.backplate,     en, true, 100 + side * 20 + 11, side);

    ImGui::EndChild();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor();
}

// ---------------- Spinning Gradient FOV Circle with Fill + Outline ----------------
void RenderFovCircle(float radius, bool enabled) {
    float dt = ImGui::GetIO().DeltaTime;
    float target = enabled ? radius : 0.0f;
    g_anim_fov_radius = SmoothDamp(g_anim_fov_radius, target, 12.0f, dt);
    if (g_anim_fov_radius < 1.0f) return;

    g_fov_spin_time += dt * 1.2f;
    ImGuiIO& io = ImGui::GetIO();
    ImVec2 center = ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f);
    ImDrawList* dl = ImGui::GetBackgroundDrawList();

    const int segments = 144;
    const float thickness = 3.5f;
    float fill_alpha = (float)g_cfg.fov_opacity / 100.0f;

    // FOV Fill (triangle fan with low alpha gradient)
    if (g_cfg.fov_fill) {
        for (int i = 0; i < segments; ++i) {
            float t0 = (float)i / segments, t1 = (float)(i + 1) / segments;
            float a0 = t0 * 6.28318f - 1.5708f, a1 = t1 * 6.28318f - 1.5708f;
            ImVec2 p0(center.x + cosf(a0) * g_anim_fov_radius, center.y + sinf(a0) * g_anim_fov_radius);
            ImVec2 p1(center.x + cosf(a1) * g_anim_fov_radius, center.y + sinf(a1) * g_anim_fov_radius);
            ImU32 c0 = FovGradientColor(t0, g_fov_gradient_preset, fill_alpha);
            ImU32 c1 = FovGradientColor(t1, g_fov_gradient_preset, fill_alpha);
            ImU32 cc = FovGradientColor((t0 + t1) * 0.5f, g_fov_gradient_preset, fill_alpha * 0.25f);
            dl->AddTriangleFilled(center, p0, p1, cc);
        }
    }

    // FOV Outline
    if (g_cfg.fov_outline) {
        ImDrawListFlags old_flags = dl->Flags;
        dl->Flags |= ImDrawListFlags_AntiAliasedLines;
        for (int i = 0; i < segments; ++i) {
            float t0 = (float)i / segments, t1 = (float)(i + 1) / segments;
            float a0 = t0 * 6.28318f - 1.5708f, a1 = (t1 + 0.002f) * 6.28318f - 1.5708f;
            ImVec2 p0(center.x + cosf(a0) * g_anim_fov_radius, center.y + sinf(a0) * g_anim_fov_radius);
            ImVec2 p1(center.x + cosf(a1) * g_anim_fov_radius, center.y + sinf(a1) * g_anim_fov_radius);
            dl->AddLine(p0, p1, FovGradientColor(t0, g_fov_gradient_preset), thickness);
        }
        dl->Flags = old_flags;
    }
}

// ---------------- Main Menu ----------------
void RenderRainbowSixMenu(bool* p_open) {
    if (!g_config_initialized) { g_config_initialized = true; InitializeConfig(); }

    float dt = ImGui::GetIO().DeltaTime;
    g_menu_open_alpha = SmoothDamp(g_menu_open_alpha, *p_open ? 1.0f : 0.0f, 14.0f, dt);
    if (!*p_open && g_menu_open_alpha < 0.02f) { g_menu_open_alpha = 0.0f; return; }

    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, g_menu_open_alpha);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 10.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, COL_BG_ROOT);
    ImGui::PushStyleColor(ImGuiCol_Border, COL_SEP);

    ImGui::SetNextWindowSize(ImVec2(1060.0f, 680.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSizeConstraints(ImVec2(920.0f, 560.0f), ImVec2(1600.0f, 960.0f));

    static bool first_frame = true;
    if (first_frame) {
        ImGuiIO& io = ImGui::GetIO();
        ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f - 530.0f, io.DisplaySize.y * 0.5f - 340.0f), ImGuiCond_Always);
        first_frame = false;
    }

    ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse |
                             ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar |
                             ImGuiWindowFlags_NoScrollWithMouse;
    if (!ImGui::Begin("##ref_r6", nullptr, flags)) {
        ImGui::End(); ImGui::PopStyleColor(2); ImGui::PopStyleVar(4); return;
    }

    static int active_main = 1;
    static bool visuals_expanded = false;
    static int visuals_sub = 0;

    ConfigState& cfg = g_cfg;

    float target_expand = (active_main == 0 && visuals_expanded) ? 1.0f : 0.0f;
    g_visuals_expand_t = SmoothDamp(g_visuals_expand_t, target_expand, 14.0f, dt);
    if (fabsf(g_visuals_expand_t - target_expand) < 0.005f) g_visuals_expand_t = target_expand;

    int page_key = active_main * 10 + (active_main == 0 ? visuals_sub : 0);
    if (page_key != g_last_page_key) { g_page_fade = 0.0f; g_last_page_key = page_key; }
    g_page_fade = SmoothDamp(g_page_fade, 1.0f, 12.0f, dt);

    float sub_target = (g_active_subpanel >= 0) ? 1.0f : 0.0f;
    g_subpanel_alpha = SmoothDamp(g_subpanel_alpha, sub_target, 14.0f, dt);

    // ---------------- Sidebar ----------------
    const float side_w = 200.0f;
    ImGui::PushStyleColor(ImGuiCol_ChildBg, COL_BG_SIDE);
    ImGui::BeginChild("##side", ImVec2(side_w, 0), false,
        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

    ImGui::SetCursorPos(ImVec2(16, 14));
    ImGui::TextColored(Accent(), "WAVEY // OVERLAY");
    ImGui::SetCursorPosX(16);
    ImGui::TextDisabled("by Wavey (W4vers)");
    ImGui::Dummy(ImVec2(0, 14));

    float target_indicator_y = -1.0f;
    if (SidebarRow("Visuals", ICON_VISUALS, active_main == 0, &target_indicator_y)) {
        if (active_main == 0) visuals_expanded = !visuals_expanded;
        else { active_main = 0; visuals_expanded = true; visuals_sub = 0; }
    }
    if (g_visuals_expand_t > 0.01f) {
        float clip_h = 60.0f * g_visuals_expand_t;
        ImGui::BeginChild("##visuals_sub_clip", ImVec2(0, clip_h), false,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
        if (SidebarRow("Players", ICON_PLAYERS, visuals_sub == 0, nullptr, true)) visuals_sub = 0;
        if (SidebarRow("Objects", ICON_OBJECTS, visuals_sub == 1, nullptr, true)) visuals_sub = 1;
        ImGui::EndChild();
    }
    ImGui::Dummy(ImVec2(0, 8.0f));
    if (SidebarRow("Aimbot", ICON_AIMBOT, active_main == 1, &target_indicator_y)) { active_main = 1; visuals_expanded = false; }
    if (SidebarRow("Miscellaneous", ICON_MISC, active_main == 2, &target_indicator_y)) { active_main = 2; visuals_expanded = false; }
    if (SidebarRow("Free Camera", ICON_FREECAM, active_main == 3, &target_indicator_y)) { active_main = 3; visuals_expanded = false; }
    if (SidebarRow("Settings", ICON_SETTINGS, active_main == 4, &target_indicator_y)) { active_main = 4; visuals_expanded = false; }

    // Themed animated sidebar selection pill
    if (target_indicator_y >= 0.0f) {
        if (!g_anim_indicator_init) { g_anim_indicator_y = target_indicator_y; g_anim_indicator_init = true; }
        else g_anim_indicator_y = SmoothDamp(g_anim_indicator_y, target_indicator_y, 16.0f, dt);

        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImVec2 wp = ImGui::GetWindowPos();
        float x0 = wp.x + 8.0f, x1 = wp.x + side_w - 8.0f;
        float y0 = g_anim_indicator_y, y1 = y0 + 36.0f;
        dl->AddRectFilled(ImVec2(x0, y0), ImVec2(x1, y1),
            ImGui::ColorConvertFloat4ToU32(SidebarSelBg()), 5.0f);
        dl->AddRectFilled(ImVec2(x0, y0 + 4.0f), ImVec2(x0 + 2.5f, y1 - 4.0f),
            ImGui::ColorConvertFloat4ToU32(Accent()), 1.5f);
    }
    ImGui::EndChild();
    ImGui::PopStyleColor();
    ImGui::SameLine();

    // ---------------- Main Content ----------------
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, g_menu_open_alpha * g_page_fade);
    ImGui::BeginChild("##main", ImVec2(0, 0), false, ImGuiWindowFlags_None);
    ImGui::SetCursorPos(ImVec2(28, 20));

    const char* breadcrumb = "Visuals";
    if (active_main == 0) breadcrumb = visuals_sub == 0 ? "Visuals  >  Players" : "Visuals  >  Objects";
    else if (active_main == 1) breadcrumb = "Aimbot  >  Aim";
    else if (active_main == 2) breadcrumb = "Miscellaneous";
    else if (active_main == 3) breadcrumb = "Free Camera";
    else if (active_main == 4) breadcrumb = "Settings";

    ImGui::TextDisabled("%s", breadcrumb);
    ImGui::Spacing(); ImGui::Separator(); ImGui::Spacing();

    if (active_main == 0 && visuals_sub == 0) {
        // Visuals > Players: equal 2 columns
        float col_w = (ImGui::GetContentRegionAvail().x - 24.0f) * 0.5f;
        ImGui::BeginGroup();
        RenderPlayerEspColumn("Enemy ESP", "##esp_enemy_col", col_w, &cfg.enemy_enable, cfg.enemy_state, 0);
        ImGui::EndGroup();
        ImGui::SameLine(0, 24.0f);
        ImGui::BeginGroup();
        RenderPlayerEspColumn("Allies ESP", "##esp_ally_col", col_w, &cfg.ally_enable, cfg.ally_state, 1);
        ImGui::EndGroup();
    }
    else if (active_main == 0 && visuals_sub == 1) {
        // Visuals > Objects
        float col_w = (ImGui::GetContentRegionAvail().x - 24.0f) * 0.5f;

        ImGui::BeginGroup();
        ImGui::TextDisabled("Drones & Gadgets");
        ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_ChildBg, COL_BG_CARD);
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 8.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f, 12.0f));
        ImGui::BeginChild("##obj_left", ImVec2(col_w, 430.0f), true, ImGuiWindowFlags_NoScrollbar);
        CardOptionRow("Drones",       &cfg.obj_state.drones,      true, true, 200, 3);
        CardOptionRow("Drones Box",   &cfg.obj_state.drones_box,  cfg.obj_state.drones, false, -1, 3);
        CardOptionRow("Drones Name",  &cfg.obj_state.drones_name, cfg.obj_state.drones, false, -1, 3);
        CardOptionRow("Drones Dist",  &cfg.obj_state.drones_dist, cfg.obj_state.drones, false, -1, 3);
        CardOptionRow("Probes",       &cfg.obj_state.probes,      true, true, 201, 3);
        CardOptionRow("Probes Box",   &cfg.obj_state.probes_box,  cfg.obj_state.probes, false, -1, 3);
        CardOptionRow("Probes Name",  &cfg.obj_state.probes_name, cfg.obj_state.probes, false, -1, 3);
        CardOptionRow("Probes Type",  &cfg.obj_state.probes_type, cfg.obj_state.probes, false, -1, 3);
        CardOptionRow("Claymores",    &cfg.obj_state.claymores,   true, true, 202, 3);
        CardOptionRow("Claymores Box",&cfg.obj_state.claymores_box, cfg.obj_state.claymores, false, -1, 3);
        CardOptionRow("Claymores Name",&cfg.obj_state.claymores_name, cfg.obj_state.claymores, false, -1, 3);
        ImGui::EndChild();
        ImGui::PopStyleVar(2);
        ImGui::PopStyleColor();
        ImGui::EndGroup();

        ImGui::SameLine(0, 24.0f);

        ImGui::BeginGroup();
        ImGui::TextDisabled("Objectives & Utility");
        ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_ChildBg, COL_BG_CARD);
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 8.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f, 12.0f));
        ImGui::BeginChild("##obj_right", ImVec2(col_w, 430.0f), true, ImGuiWindowFlags_NoScrollbar);
        CardOptionRow("Defuser",       &cfg.obj_state.defuser,     true, true, 203, 3);
        CardOptionRow("Defuser Box",   &cfg.obj_state.defuser_box, cfg.obj_state.defuser, false, -1, 3);
        CardOptionRow("Defuser Name",  &cfg.obj_state.defuser_name,cfg.obj_state.defuser, false, -1, 3);
        CardOptionRow("Defuser Dist",  &cfg.obj_state.defuser_dist,cfg.obj_state.defuser, false, -1, 3);
        CardOptionRow("Bombs",         &cfg.obj_state.bombs,       true, true, 204, 3);
        CardOptionRow("Bombs Box",     &cfg.obj_state.bombs_box,   cfg.obj_state.bombs, false, -1, 3);
        CardOptionRow("Bombs Name",    &cfg.obj_state.bombs_name,  cfg.obj_state.bombs, false, -1, 3);
        CardOptionRow("Bombs Timer",   &cfg.obj_state.bombs_timer, cfg.obj_state.bombs, false, -1, 3);
        CardOptionRow("Barbed Wire",   &cfg.obj_state.barbed_wire, true, true, 205, 3);
        CardOptionRow("Barbed Box",    &cfg.obj_state.barbed_box,  cfg.obj_state.barbed_wire, false, -1, 3);
        CardOptionRow("Mute Jammer",   &cfg.obj_state.mute_jammer, true, true, 206, 3);
        CardOptionRow("Jammer Box",    &cfg.obj_state.jammer_box,  cfg.obj_state.mute_jammer, false, -1, 3);
        ImGui::EndChild();
        ImGui::PopStyleVar(2);
        ImGui::PopStyleColor();
        ImGui::EndGroup();
    }
    else if (active_main == 1) {
        // Aimbot page
        float col_w = (ImGui::GetContentRegionAvail().x - 24.0f) * 0.5f;

        ImGui::BeginGroup();
        ImGui::TextDisabled("Aimbot");
        ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_ChildBg, COL_BG_CARD);
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 8.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f, 12.0f));
        ImGui::BeginChild("##aim_card", ImVec2(col_w, 460.0f), true, ImGuiWindowFlags_NoScrollbar);

        CardOptionRow("Enable Aimbot", &cfg.aim_enable, true, false, -1, 2);
        ImGui::Spacing();
        AimKeyPillRow("Aim Key", cfg.aim_enable, cfg.aim_key, sizeof(cfg.aim_key));
        ImGui::Spacing();
        CardOptionRow("Visible Check", &cfg.aim_visible_check, cfg.aim_enable, true, 30, 2);
        CardOptionRow("Team Check", &cfg.aim_team_check, cfg.aim_enable, true, 31, 2);
        CardOptionRow("Prediction", &cfg.aim_prediction, cfg.aim_enable, true, 32, 2);
        static bool humanize = true, recoil = false, scope_check = false, trigger = false;
        CardOptionRow("Humanize Aim", &humanize, cfg.aim_enable, true, 33, 2);
        CardOptionRow("Recoil Control", &recoil, cfg.aim_enable, true, 34, 2);
        CardOptionRow("Scope Check", &scope_check, cfg.aim_enable, false, -1, 2);
        CardOptionRow("Triggerbot", &trigger, cfg.aim_enable, true, 35, 2);
        ImGui::Spacing();
        ImGui::TextDisabled("Target Bone");
        ImGui::Spacing();
        const char* bones[] = { "Head", "Neck", "Chest", "Pelvis" };
        ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.10f, 0.10f, 0.13f, 1.0f));
        ImGui::SetNextItemWidth(-1.0f);
        ImGui::Combo("##bone", &cfg.aim_bone, bones, IM_ARRAYSIZE(bones));
        ImGui::PopStyleColor();

        ImGui::EndChild();
        ImGui::PopStyleVar(2);
        ImGui::PopStyleColor();
        ImGui::EndGroup();

        ImGui::SameLine(0, 24.0f);

        ImGui::BeginGroup();
        ImGui::TextDisabled("FOV");
        ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_ChildBg, COL_BG_CARD);
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 8.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f, 12.0f));
        ImGui::BeginChild("##fov_card", ImVec2(col_w, 460.0f), true, ImGuiWindowFlags_NoScrollbar);

        CardOptionRow("Draw FOV", &cfg.draw_fov, true, false, -1, 2);
        ImGui::Spacing();
        AimSliderRow("FOV", &cfg.fov_px, 10, 500, "%d px");
        AimSliderRow("Smooth", &cfg.aim_smooth, 1, 20, "%d");
        AimSliderRow("Max Distance", &cfg.aim_max_dist, 100, 2000, "%d m");
        FovGradientColorRow();
        ImGui::Spacing();
        CardOptionRow("FOV Fill", &cfg.fov_fill, cfg.draw_fov, false, -1, 2);
        CardOptionRow("FOV Outline", &cfg.fov_outline, cfg.draw_fov, false, -1, 2);
        AimSliderRow("FOV Opacity", &cfg.fov_opacity, 5, 100, "%d%%");

        ImGui::EndChild();
        ImGui::PopStyleVar(2);
        ImGui::PopStyleColor();
        ImGui::EndGroup();
    }
    else if (active_main == 2) {
        // Misc
        float col_w = (ImGui::GetContentRegionAvail().x - 24.0f) * 0.5f;

        ImGui::BeginGroup();
        ImGui::TextDisabled("Movement");
        ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_ChildBg, COL_BG_CARD);
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 8.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f, 12.0f));
        ImGui::BeginChild("##misc_left", ImVec2(col_w, 360.0f), true, ImGuiWindowFlags_NoScrollbar);
        CardOptionRow("Auto Sprint", &g_misc_sprint, true, true, 400, 4);
        CardOptionRow("Bunnyhop", &g_misc_bhop, true, true, 401, 4);
        static bool quick_peek = false, nofall = false, slide = false;
        CardOptionRow("Quick Peek", &quick_peek, true, false, -1, 4);
        CardOptionRow("No Fall Damage", &nofall, true, false, -1, 4);
        CardOptionRow("Slide Boost", &slide, true, false, -1, 4);
        ImGui::EndChild();
        ImGui::PopStyleVar(2);
        ImGui::PopStyleColor();
        ImGui::EndGroup();

        ImGui::SameLine(0, 24.0f);

        ImGui::BeginGroup();
        ImGui::TextDisabled("Utility");
        ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_ChildBg, COL_BG_CARD);
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 8.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f, 12.0f));
        ImGui::BeginChild("##misc_right", ImVec2(col_w, 360.0f), true, ImGuiWindowFlags_NoScrollbar);
        CardOptionRow("Anti Flash", &g_misc_noflash, true, true, 402, 4);
        CardOptionRow("Auto Reload", &g_misc_autoreload, true, true, 403, 4);
        static bool instant_swap = false, gadget_esp = true, quick_use = true;
        CardOptionRow("Instant Swap", &instant_swap, true, false, -1, 4);
        CardOptionRow("Gadget ESP", &gadget_esp, true, false, -1, 4);
        CardOptionRow("Quick Use", &quick_use, true, false, -1, 4);
        ImGui::EndChild();
        ImGui::PopStyleVar(2);
        ImGui::PopStyleColor();
        ImGui::EndGroup();
    }
    else if (active_main == 3) {
        // Free Camera
        float col_w = (ImGui::GetContentRegionAvail().x - 24.0f) * 0.5f;

        ImGui::BeginGroup();
        ImGui::TextDisabled("Camera");
        ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_ChildBg, COL_BG_CARD);
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 8.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f, 12.0f));
        ImGui::BeginChild("##fc_left", ImVec2(col_w, 360.0f), true, ImGuiWindowFlags_NoScrollbar);
        CardOptionRow("Enable Free Cam", &g_cam_enable, true, true, 500, 5);
        CardOptionRow("Lock Position", &g_cam_lock, g_cam_enable, false, -1, 5);
        AimSliderRow("Speed", &g_cam_speed, 1, 20, "%d");
        AimSliderRow("Camera FOV", &g_cam_fov, 50, 150, "%d");
        ImGui::EndChild();
        ImGui::PopStyleVar(2);
        ImGui::PopStyleColor();
        ImGui::EndGroup();

        ImGui::SameLine(0, 24.0f);

        ImGui::BeginGroup();
        ImGui::TextDisabled("Controls");
        ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_ChildBg, COL_BG_CARD);
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 8.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f, 12.0f));
        ImGui::BeginChild("##fc_right", ImVec2(col_w, 360.0f), true, ImGuiWindowFlags_NoScrollbar);
        static char fc_toggle[16] = "F8", fc_up[16] = "Space", fc_down[16] = "Ctrl";
        ImGui::TextDisabled("Toggle Key");
        ImGui::InputText("##fc_toggle", fc_toggle, sizeof(fc_toggle));
        ImGui::TextDisabled("Fly Up Key");
        ImGui::InputText("##fc_up", fc_up, sizeof(fc_up));
        ImGui::TextDisabled("Fly Down Key");
        ImGui::InputText("##fc_down", fc_down, sizeof(fc_down));
        ImGui::TextWrapped("Placeholder controls for Free Camera movement.");
        ImGui::EndChild();
        ImGui::PopStyleVar(2);
        ImGui::PopStyleColor();
        ImGui::EndGroup();
    }
    else if (active_main == 4) {
        // Settings
        float col_w = (ImGui::GetContentRegionAvail().x - 24.0f) * 0.5f;

        ImGui::BeginGroup();
        ImGui::TextDisabled("Configuration");
        ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_ChildBg, COL_BG_CARD);
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 8.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f, 12.0f));
        ImGui::BeginChild("##cfg_card", ImVec2(col_w, 430.0f), true, ImGuiWindowFlags_NoScrollbar);

        ImGui::TextDisabled("Saved Config");
        std::string selected_filename = g_selected_config + ".config";
        ImGui::SetNextItemWidth(-1.0f);
        if (ImGui::BeginCombo("##config_select", selected_filename.c_str())) {
            for (const std::string& name : g_config_files) {
                std::string filename = name + ".config";
                bool selected = name == g_selected_config;
                if (ImGui::Selectable(filename.c_str(), selected)) g_selected_config = name;
                if (selected) ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }

        float bw = (ImGui::GetContentRegionAvail().x - 8.0f) * 0.5f;
        if (ImGui::Button("Load Config", ImVec2(bw, 34.0f))) {
            std::string path = g_selected_config + ".config";
            if (LoadConfigFromFile(path.c_str(), g_cfg)) {
                g_fov_gradient_preset = g_cfg.fov_gradient_preset;
                g_theme_idx = g_cfg.theme_idx;
                g_config_status = "Loaded " + path + ".";
            } else g_config_status = "Failed to load " + path + ".";
        }
        ImGui::SameLine();
        if (ImGui::Button("Save Config", ImVec2(bw, 34.0f))) {
            g_cfg.fov_gradient_preset = g_fov_gradient_preset;
            g_cfg.theme_idx = g_theme_idx;
            std::string path = g_selected_config + ".config";
            if (SaveConfigToFile(path.c_str(), g_cfg)) g_config_status = "Saved " + path + ".";
            else g_config_status = "Failed to save " + path + ".";
        }

        ImGui::Spacing();
        ImGui::TextDisabled("Default: %s", (g_default_config + ".config").c_str());
        if (ImGui::Button("Set Selected as Default", ImVec2(-1.0f, 34.0f))) {
            if (SaveDefaultConfigName(g_selected_config)) {
                g_default_config = g_selected_config;
                g_config_status = "Default config set to " + g_selected_config + ".config.";
            } else g_config_status = "Failed to save the default config setting.";
        }

        ImGui::Spacing();
        static char new_config_name[64] = "";
        ImGui::TextDisabled("Create Config");
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 88.0f);
        ImGui::InputText("##new_config_name", new_config_name, sizeof(new_config_name));
        ImGui::SameLine();
        if (ImGui::Button("Save As", ImVec2(80.0f, 0.0f))) {
            std::string name = new_config_name;
            if (!IsValidConfigName(name)) g_config_status = "Use 1-63 letters, numbers, spaces, '_' or '-'.";
            else if (std::find(g_config_files.begin(), g_config_files.end(), name) != g_config_files.end())
                g_config_status = "That config already exists; select it and use Save Config.";
            else {
                g_cfg.fov_gradient_preset = g_fov_gradient_preset;
                g_cfg.theme_idx = g_theme_idx;
                std::string path = name + ".config";
                if (!SaveConfigToFile(path.c_str(), g_cfg)) g_config_status = "Failed to create " + path + ".";
                else if (RefreshConfigFiles()) { g_selected_config = name; g_config_status = "Created " + path + "."; }
            }
        }
        if (!g_config_status.empty()) { ImGui::Spacing(); ImGui::TextWrapped("%s", g_config_status.c_str()); }

        ImGui::EndChild();
        ImGui::PopStyleVar(2);
        ImGui::PopStyleColor();
        ImGui::EndGroup();

        ImGui::SameLine(0, 24.0f);

        ImGui::BeginGroup();
        ImGui::TextDisabled("Appearance & About");
        ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_ChildBg, COL_BG_CARD);
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 8.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f, 12.0f));
        ImGui::BeginChild("##about_card", ImVec2(col_w, 430.0f), true, ImGuiWindowFlags_NoScrollbar);

        ImGui::TextDisabled("Theme");
        const char* theme_names[] = { "Violet", "Crimson", "Neon Cyan", "Emerald" };
        ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.10f, 0.10f, 0.13f, 1.0f));
        ImGui::SetNextItemWidth(-1.0f);
        ImGui::Combo("##theme_select", &g_theme_idx, theme_names, IM_ARRAYSIZE(theme_names));
        ImGui::PopStyleColor();
        g_cfg.theme_idx = g_theme_idx;

        ImGui::Spacing();
        CardOptionRow("Streamproof", &cfg.streamproof, true, false, -1, 0);
        ImGui::TextWrapped("Exclude this overlay from supported screen captures.");
        ImGui::Spacing();
        CardOptionRow("Animations", &g_ui_anim, true, false, -1, 0);
        CardOptionRow("Tooltips", &g_ui_tooltips, true, false, -1, 0);
        ImGui::TextDisabled("UI Scale");
        ImGui::PushStyleColor(ImGuiCol_SliderGrab, Accent());
        ImGui::SetNextItemWidth(-1.0f);
        ImGui::SliderFloat("##ui_scale", &g_ui_scale, 0.8f, 1.4f, "%.2fx");
        ImGui::PopStyleColor();

        ImGui::Spacing();
        ImGui::TextDisabled("Build ID");
        ImGui::SameLine(); ImGui::Text("%s", g_build_id.c_str());
        ImGui::TextDisabled("Build Date");
        ImGui::SameLine(); ImGui::Text("December 26 2026");
        ImGui::TextWrapped("Configs are saved as obfuscated .config files. They are meant to be shared, not hand-edited.");

        ImGui::EndChild();
        ImGui::PopStyleVar(2);
        ImGui::PopStyleColor();
        ImGui::EndGroup();
    }

    ImVec2 main_pos = ImGui::GetWindowPos();
    ImVec2 main_size = ImGui::GetWindowSize();

    ImGui::EndChild();
    ImGui::PopStyleVar();

    ImGui::End();
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(4);

    if (g_active_subpanel >= 0) {
        RenderAttachedPanel(g_active_subpanel, g_active_subpanel_side, main_pos, main_size, dt);
    }

    RenderFovCircle((float)cfg.fov_px, cfg.draw_fov);
}

// ---------------- Watermark ----------------
void RenderWatermark() {
    char time_buf[32];
    GetLiveTimeString(time_buf, sizeof(time_buf));

    ImGui::SetNextWindowPos(ImVec2(14, 14), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.35f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 6.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f, 6.0f));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.04f, 0.04f, 0.05f, 0.55f));
    ImVec4 ac = Accent();
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(ac.x, ac.y, ac.z, 0.55f));

    ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing |
        ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoMove;

    if (ImGui::Begin("##watermark", nullptr, flags)) {
        ImGui::TextColored(Accent(), "WAVEY // OVERLAY");
        ImGui::SameLine();
        ImGui::TextDisabled("| W4vers | %s", time_buf);
    }
    ImGui::End();
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(2);
}