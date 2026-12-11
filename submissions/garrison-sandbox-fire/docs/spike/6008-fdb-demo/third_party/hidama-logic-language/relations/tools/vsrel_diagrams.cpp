// SPDX-License-Identifier: Apache-2.0
// vsrel_diagrams - railroad Lottie viewer for vsrel.
// Reuses the working compiler (relations/compiler/vsrel.cpp) as the source
// of truth (grammar + semantics): vsrel_to_json() turns shrubbery text into
// KHR_interactivity graph JSON. This tool walks that graph and emits a
// self-contained GitHub-friendly Lottie (.lottie / .lot) railroad:
//   * one labelled box per operation, in compiler flow order;
//   * a vertical backbone rail through the boxes;
//   * each node's non-primary out-socket(s) as labelled elbow arcs to targets
//     (microKanren disjunction, fanned to the right);
//   * staggered draw-in animation.
// Only vsrel Appendix text-form primitives are labelled. KHR ops outside them
// keep their symbol; other KHR ops print literally.
#include "vsrel.cpp"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

struct JsonNode {
    enum Kind { N_OBJECT, N_ARRAY, N_STR, N_NUM, N_BOOL, N_NULL };
    Kind kind = N_NULL;
    std::string text; double num = 0.0; bool bval = false;
    std::vector<std::string> keys;
    std::vector<JsonNode> vals;
    const JsonNode* find(const std::string& k) const {
        for (size_t i = 0; i < keys.size(); ++i) if (keys[i] == k) return &vals[i];
        return nullptr;
    }
};

static JsonNode jpr(const char* s, int n, int& pos) {
    auto skip = [&]() { while (pos < n && std::isspace(static_cast<unsigned char>(s[pos]))) ++pos; };
    skip(); JsonNode r;
    if (pos >= n) return r;
    char c = s[pos];
    if (c == '{') {
        ++pos; skip(); r.kind = JsonNode::N_OBJECT;
        if (pos < n && s[pos] == '}') { ++pos; return r; }
        for (;;) {
            skip(); int st = pos; ++pos;
            while (pos < n && s[pos] != '"') { if (s[pos] == '\\') ++pos; ++pos; }
            r.keys.push_back(std::string(s + st, pos - st - 1));
            ++pos; skip();
            if (pos < n && s[pos] == ':') { ++pos; skip(); }
            r.vals.push_back(jpr(s, n, pos)); skip();
            if (pos < n && s[pos] == ',') { ++pos; continue; }
            break;
        }
        if (pos < n && s[pos] == '}') ++pos; return r;
    }
    if (c == '[') {
        ++pos; skip(); r.kind = JsonNode::N_ARRAY;
        if (pos < n && s[pos] == ']') { ++pos; return r; }
        for (;;) { skip(); r.vals.push_back(jpr(s,n,pos)); skip();
            if (pos < n && s[pos] == ',') { ++pos; continue; } break; }
        if (pos < n && s[pos] == ']') ++pos; return r;
    }
    if (c == '"') {
        ++pos; int st = pos;
        std::string t;
        while (pos < n && s[pos] != '"') { if (s[pos] == '\\') { ++pos; if (pos < n) t += s[pos]; } else t += s[pos]; ++pos; }
        ++pos; r.kind = JsonNode::N_STR; r.text = t; return r;
    }
    if (c == '-' || (c >= '0' && c <= '9')) {
        int st = pos;
        while (pos < n && (std::isdigit(static_cast<unsigned char>(s[pos])) || s[pos]=='.' || s[pos]=='e' || s[pos]=='E' || s[pos]=='+' || s[pos]=='-')) ++pos;
        r.kind = JsonNode::N_NUM; r.num = std::strtod(s + st, nullptr); return r;
    }
    if (std::string_view(s+pos) == "true") { r.kind = JsonNode::N_BOOL; r.bval = true; pos += 4; return r; }
    if (std::string_view(s+pos) == "false") { r.kind = JsonNode::N_BOOL; r.bval = false; pos += 5; return r; }
    if (std::string_view(s+pos) == "null") { r.kind = JsonNode::N_NULL; pos += 4; return r; }
    return r;
}
static JsonNode json_parse(const std::string& p) { int pos = 0; return jpr(p.c_str(), (int)p.size(), pos); }
static std::string vtext(const JsonNode& p) {
    if (p.kind == JsonNode::N_STR) return p.text;
    if (p.kind == JsonNode::N_NUM) return (p.num == (long long)p.num) ? std::to_string((long long)p.num) : std::to_string(p.num);
    if (p.kind == JsonNode::N_BOOL) return p.bval ? "true" : "false";
    return "null";
}
static std::string short_val(const JsonNode& p) {
    const JsonNode* nv = p.find("node");
    if (nv && nv->kind == JsonNode::N_NUM) {
        const JsonNode* sk = p.find("socket");
        std::string r = std::to_string((int)nv->num);
        if (sk && sk->kind == JsonNode::N_STR && !sk->text.empty()) r = "slot " + sk->text;
        return r;
    }
    const JsonNode* v = p.find("value");
    if (v && v->kind == JsonNode::N_ARRAY) {
        std::string o = "["; int c = 0;
        for (const auto& a : v->vals) { if (c >= 3) break; o += (c ? ", " : "") + vtext(a); ++c; }
        if (v->vals.size() > 3) o += " ...]"; else o += "]"; return o;
    }
    return v ? vtext(*v) : "val";
}

static std::string label_node(const JsonNode& n, const std::vector<JsonNode>& decls,
                              const std::vector<JsonNode>& events) {
    int di = -1;
    if (const JsonNode* d = n.find("declaration")) di = (int)d->num;
    std::string op = "?";
    if (di >= 0 && di < (int)decls.size()) {
        const JsonNode* o = decls[di].find("op");
        if (o && o->kind == JsonNode::N_STR) op = o->text;
    }
    if (op == "event/receive") {
        const JsonNode* ev = n.find("configuration") ? n.find("configuration")->find("event") : nullptr;
        std::string name = "?";
        if (ev && ev->kind == JsonNode::N_ARRAY && !ev->vals.empty() && ev->vals[0].kind == JsonNode::N_NUM) {
            int idx = (int)ev->vals[0].num;
            if (idx >= 0 && idx < (int)events.size() && events[idx].find("id")) name = events[idx].find("id")->text;
        }
        return std::string("relation ") + name + " (";
    }
    if (op == "event/apply") {
        const JsonNode* conf = n.find("configuration");
        std::string name = "?";
        const JsonNode* ev = conf ? conf->find("event") : nullptr;
        if (ev && ev->kind == JsonNode::N_ARRAY && !ev->vals.empty() && ev->vals[0].kind == JsonNode::N_NUM) {
            int idx = (int)ev->vals[0].num;
            if (idx >= 0 && idx < (int)events.size() && events[idx].find("id")) name = events[idx].find("id")->text;
        }
        std::string args;
        const JsonNode* vals = n.find("values");
        if (vals && vals->kind == JsonNode::N_OBJECT)
            for (size_t i = 0; i < vals->keys.size() && args.size() < 40; ++i)
                args += (args.empty() ? "" : ",") + vals->keys[i] + ":" + short_val(vals->vals[i]);
        return name + "(" + args + ")";
    }
    if (op == "event/onStart") return "run / on start";
    if (op == "debug/log") {
        const JsonNode* cfg = n.find("configuration");
        std::string m = "";
        if (cfg) {
            const JsonNode* msg = cfg->find("message");
            if (msg && msg->kind == JsonNode::N_OBJECT) {
                const JsonNode* val = msg->find("value");
                if (val && val->kind == JsonNode::N_ARRAY && !val->vals.empty()) m = val->vals[0].text;
            }
        }
        const JsonNode* values = n.find("values");
        std::string vs;
        if (values && values->kind == JsonNode::N_OBJECT)
            for (size_t i = 0; i < values->keys.size() && vs.size() < 30; ++i)
                vs += " {" + values->keys[i] + " }";
        return "log(" + m + (vs.size() ? " " + vs : "") + ")";
    }
    if (op == "variable/set") return ":=";
    if (op == "variable/get") return "get";
    if (op == "match/fresh") return "fresh";
    if (op == "type/match") return "==";
    if (op == "math/eq")    return "==";
    if (op == "flow/case") return "conde";
    if (op == "flow/branch") return "if";
    if (op == "flow/while")  return "while";
    if (op == "flow/switch") return "switch";
    if (op == "math/add") return "+";
    if (op == "math/sub") return "-";
    if (op == "math/mul") return "*";
    if (op == "math/div") return "/";
    if (op == "math/rem") return "%";
    if (op == "math/lt") return "<";
    if (op == "math/le") return "<=";
    return op;
}

namespace lt {
    static std::string out;
    static std::string quote(const std::string& p) {
        std::string r;
        for (unsigned char c : p) {
            if (c == '\\') r += "\\\\";
            else if (c == '"') r += "\\\"";
            else r += c;
        }
        return "\"" + r + "\"";
    }
    static void k(const std::string& key) { out += quote(key) + ":"; }
    static void num(double d) { out += std::to_string(d); }
    static void b(bool v) { out += v ? "true" : "false"; }
    static void s(const std::string& p) { out += quote(p); }
    static void arr_begin() { out += "["; }
    static void arr_end()   { out += "]"; }
    static void obj_begin() { out += "{"; }
    static void obj_end()   { out += "}"; }
    static void sep() { out += ","; }
} // namespace lt

static void render_graph(const JsonNode& g) {
    const JsonNode* nodes = g.find("nodes");
    const JsonNode* decls = g.find("declarations");
    const JsonNode* events = g.find("events");
    if (!nodes || nodes->kind != JsonNode::N_ARRAY) return;
    const int N = (int)nodes->vals.size();
    const int W = 540; const int ROW = 52; const int RAILX = 260;
    const int BOXW = 220; const int BOXH = 30;
    const int SIDE = RAILX + BOXW/2 + 50;
    const int H = 70 + N * ROW;
    const int DUR = 180;
    const int STAG = N > 0 ? (DUR - 30) / N : 0;

    lt::out = "{}";
    lt::obj_begin();
    lt::k("version"); lt::num(5.12); lt::sep();
    lt::k("w"); lt::num((double)W); lt::sep();
    lt::k("h"); lt::num((double)H); lt::sep();
    lt::k("fps"); lt::num(60.0); lt::sep();
    lt::k("mixInMode"); lt::s("additive"); lt::sep();
    lt::k("layers"); lt::arr_begin();

    // ---- background layer ----
    lt::obj_begin();
    lt::k("name"); lt::s("bg"); lt::sep();
    lt::k("p"); lt::arr_begin();
        lt::arr_begin(); lt::num((double)W/2); lt::sep(); lt::num((double)H/2); lt::arr_end(); lt::sep();
        lt::arr_begin(); lt::num((double)W/2); lt::sep(); lt::num((double)H/2); lt::arr_end(); lt::sep();
    lt::arr_end(); lt::sep();
    lt::k("tf"); lt::num(100.0); lt::sep(); lt::k("st"); lt::num(0.0); lt::sep();
    lt::k("op"); lt::arr_begin();
        lt::arr_begin(); lt::num(0.0); lt::sep(); lt::num(1.0); lt::arr_end(); lt::sep();
        lt::arr_begin(); lt::num(0.0); lt::sep(); lt::num(1.0); lt::arr_end(); lt::sep();
    lt::arr_end(); lt::sep();
    lt::k("s"); lt::arr_begin();
        lt::obj_begin(); lt::k("r"); lt::num(8.0); lt::sep();
        lt::k("s"); lt::arr_begin();
            lt::num((double)-W/2); lt::sep(); lt::num((double)-H/2); lt::sep(); lt::num((double)W); lt::sep(); lt::num((double)H); lt::arr_end(); lt::sep();
        lt::k("t"); lt::arr_begin();
            lt::obj_begin(); lt::k("c"); lt::s("fafafa"); lt::sep(); lt::k("f"); lt::b(true); lt::sep(); lt::arr_end(); lt::sep();
        lt::arr_end(); lt::sep();
        lt::k("p"); lt::arr_begin(); lt::arr_begin(); lt::num(0.0); lt::sep(); lt::num(0.0); lt::arr_end(); lt::sep(); lt::arr_end(); lt::sep();
        lt::k("r"); lt::num(8.0); lt::sep();
    lt::arr_end(); lt::sep();
    lt::obj_end(); lt::sep();

    // ---- rail layer ----
    lt::obj_begin();
    lt::k("name"); lt::s("rail"); lt::sep();
    lt::k("p"); lt::arr_begin();
        lt::arr_begin(); lt::num(0.0); lt::sep(); lt::num(0.0); lt::arr_end(); lt::sep();
        lt::arr_begin(); lt::num(0.0); lt::sep(); lt::num(0.0); lt::arr_end(); lt::sep();
    lt::arr_end(); lt::sep();
    lt::k("tf"); lt::num(100.0); lt::sep(); lt::k("st"); lt::num(0.0); lt::sep();
    lt::k("op"); lt::arr_begin(); lt::arr_begin(); lt::num(0.0); lt::sep(); lt::num(1.0); lt::arr_end(); lt::sep(); lt::arr_end(); lt::sep();
    lt::k("s"); lt::arr_begin();
        lt::obj_begin();
            lt::k("p"); lt::arr_begin();
                // vertical backbone
                lt::arr_begin(); lt::num((double)RAILX); lt::sep(); lt::num((double)(H-30)); lt::arr_end(); lt::sep();
                lt::arr_begin(); lt::num((double)RAILX); lt::sep(); lt::num((double)(H-30)); lt::arr_end(); lt::sep();
                lt::arr_end(); lt::sep();
                lt::k("c"); lt::s("546070"); lt::sep();
                lt::k("t"); lt::num(2.0); lt::sep();
                lt::k("s"); lt::arr_begin(); lt::num(0.0); lt::sep(); lt::num(0.0); lt::sep(); lt::num((double)W); lt::arr_end(); lt::sep();
            lt::obj_end();
            // side arcs
            for (int i = 0; i < N; ++i) {
                const JsonNode* flows = nodes->vals[i].find("flows");
                if (flows && flows->kind == JsonNode::N_OBJECT && !flows->vals.empty()) {
                    int side = 0;
                    for (size_t k = 0; k < flows->vals.size(); ++k) {
                        const JsonNode* nv = flows->vals[k].find("node");
                        int tn = nv ? (int)nv->num : -1;
                        std::string sock = flows->keys[k];
                        if (tn >= 0 && tn < N && tn != i) {
                            double yi = (double)60 + i * ROW;
                            double yj = (double)60 + tn * ROW;
                            double xE = (double)SIDE + (int)side * 20;
                            lt::sep();
                            lt::obj_begin();
                                lt::k("p"); lt::arr_begin();
                                    lt::arr_begin(); lt::num((double)RAILX + BOXW/2); lt::sep(); lt::num(yi); lt::arr_end(); lt::sep();
                                    lt::arr_begin(); lt::num((double)xE); lt::sep(); lt::num(yi); lt::arr_end(); lt::sep();
                                    lt::arr_begin(); lt::num((double)xE); lt::sep(); lt::num(yj); lt::arr_end(); lt::sep();
                                    lt::arr_begin(); lt::num((double)RAILX + BOXW/2 + 10); lt::sep(); lt::num(yj); lt::arr_end(); lt::sep();
                                lt::arr_end(); lt::sep();
                                lt::k("c"); lt::s("546070"); lt::sep();
                                lt::k("t"); lt::num(1.5); lt::sep();
                                lt::k("s"); lt::arr_begin(); lt::num(0.0); lt::sep(); lt::num(0.0); lt::sep(); lt::num((double)W); lt::arr_end(); lt::sep();
                            lt::obj_end();
                        }
                        ++side;
                    }
                }
            }
        lt::arr_end(); lt::sep();
    lt::obj_end(); lt::sep();

    // ---- per-node boxes ----
    for (int i = 0; i < N; ++i) {
        const JsonNode& n = nodes->vals[i];
        std::string label = label_node(n,
            decls ? decls->vals : std::vector<JsonNode>(),
            events ? events->vals : std::vector<JsonNode>());
        double y = (double)60 + i * ROW;
        double delay = (double)i * STAG;

        // box shape
        lt::obj_begin();
            lt::k("name"); lt::s("box"); lt::sep();
            lt::k("p"); lt::arr_begin();
                lt::arr_begin(); lt::num((double)RAILX); lt::sep(); lt::num(y); lt::arr_end(); lt::sep();
                lt::arr_begin(); lt::num((double)RAILX); lt::sep(); lt::num(y); lt::arr_end(); lt::sep();
            lt::arr_end(); lt::sep();
            lt::k("tf"); lt::num(100.0); lt::sep(); lt::k("st"); lt::num(delay); lt::sep();
            lt::k("op"); lt::arr_begin();
                lt::arr_begin(); lt::num(delay); lt::sep(); lt::num(delay + 10); lt::arr_end(); lt::sep();
                lt::arr_begin(); lt::num(delay + 10); lt::sep(); lt::num(delay + 10); lt::arr_end(); lt::sep();
            lt::arr_end(); lt::sep();
            lt::k("s"); lt::arr_begin();
                lt::obj_begin();
                    lt::k("r"); lt::num(6.0); lt::sep();
                    lt::k("s"); lt::arr_begin();
                        lt::num((double)RAILX - BOXW/2); lt::sep(); lt::num(y - BOXH/2); lt::sep(); lt::num((double)BOXW); lt::sep(); lt::num((double)BOXH); lt::arr_end(); lt::sep();
                    lt::k("t"); lt::arr_begin();
                        lt::obj_begin(); lt::k("c"); lt::s("ffffff"); lt::sep(); lt::k("f"); lt::b(true); lt::sep(); lt::arr_end(); lt::sep();
                    lt::k("s"); lt::arr_begin();
                        lt::arr_begin(); lt::num((double)RAILX - BOXW/2); lt::sep(); lt::num(y - BOXH/2); lt::sep(); lt::num((double)BOXW); lt::sep(); lt::num((double)BOXH); lt::arr_end(); lt::sep();
                    lt::arr_end(); lt::sep();
                    lt::k("p"); lt::arr_begin(); lt::arr_begin(); lt::num(0.0); lt::sep(); lt::num(0.0); lt::arr_end(); lt::sep(); lt::arr_end(); lt::sep();
                    lt::k("r"); lt::num(6.0); lt::sep();
                lt::obj_end(); lt::sep();
            lt::arr_end(); lt::sep();
        lt::obj_end(); lt::sep();

        // label
        lt::obj_begin();
            lt::k("name"); lt::s("label"); lt::sep();
            lt::k("p"); lt::arr_begin();
                lt::arr_begin(); lt::num((double)RAILX); lt::sep(); lt::num(y); lt::arr_end(); lt::sep();
                lt::arr_begin(); lt::num((double)RAILX); lt::sep(); lt::num(y); lt::arr_end(); lt::sep();
            lt::arr_end(); lt::sep();
            lt::k("tf"); lt::num(100.0); lt::sep(); lt::k("st"); lt::num(delay); lt::sep();
            lt::k("op"); lt::arr_begin();
                lt::arr_begin(); lt::num(delay); lt::sep(); lt::num(delay + 10); lt::arr_end(); lt::sep();
                lt::arr_begin(); lt::num(delay + 10); lt::sep(); lt::num(delay + 10); lt::arr_end(); lt::sep();
            lt::arr_end(); lt::sep();
            lt::k("t"); lt::obj_begin();
                lt::k("s"); lt::obj_begin();
                    lt::k("p"); lt::s("center"); lt::sep();
                    lt::k("t"); lt::s(label); lt::sep();
                    lt::k("c"); lt::s("202124"); lt::sep();
                    lt::k("s"); lt::arr_begin();
                        lt::obj_begin();
                            lt::k("s"); lt::num(12.0); lt::sep();
                            lt::k("f"); lt::s("ui-monospace,SFMono-Mono,Menlo,monospace"); lt::sep();
                        lt::obj_end(); lt::sep();
                    lt::arr_end(); lt::sep();
                    lt::k("p"); lt::arr_begin(); lt::num(26.0); lt::sep(); lt::num(0.0); lt::sep(); lt::arr_end(); lt::sep();
                    lt::k("r"); lt::num((double)(RAILX + BOXW/2)); lt::sep();
                lt::obj_end(); lt::sep();
            lt::obj_end(); lt::sep();
        lt::obj_end(); lt::sep();
    }
    lt::arr_end(); lt::sep();
    lt::obj_end();
    lt::obj_end();
}

static void render_file(const std::string& in, const std::string& out) {
    FILE* f = std::fopen(in.c_str(), "rb");
    if (!f) { std::fprintf(stderr, "cannot open %s\n", in.c_str()); return; }
    std::vector<char> buf(4096); std::string src; size_t n;
    while ((n = std::fread(buf.data(), 1, buf.size(), f)) > 0) src.append(buf.data(), n);
    std::fclose(f);
    std::string json;
    String srcc(src.c_str()); String outc;
    VkrErrorText e;
    if (!vsrel_to_json(srcc, outc, e)) { return; }
    json = std::string(outc.get_data());
    JsonNode root = json_parse(json);
    const JsonNode* ext = root.find("extensions");
    if (!ext) { std::fprintf(stderr, "no extensions\n"); return; }
    const JsonNode* khri = ext->find("KHR_interactivity");
    if (!khri) { std::fprintf(stderr, "no KHR_interactivity\n"); return; }
    const JsonNode* graphs = khri->find("graphs");
    if (graphs && graphs->kind == JsonNode::N_ARRAY && !graphs->vals.empty()) {
        const JsonNode& gg = graphs->vals.back();
        render_graph(gg);
    }
    FILE* o = std::fopen(out.c_str(), "wb");
    if (o) {
        std::fwrite(lt::out.data(), 1, lt::out.size(), o);
        std::fclose(o);
        std::fprintf(stderr, "wrote %s (%zu bytes)\n", out.c_str(), lt::out.size());
    }
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: vsrel_diagrams <in.vsrel> [out.lottie]\n");
        return 2;
    }
    if (std::string_view(argv[1]) == "--all") {
        std::string dir = "diagrams/";
        std::filesystem::create_directories(dir);
        for (auto const& entry : std::filesystem::directory_iterator("examples")) {
            std::string nm = entry.path().filename().string();
            if (nm.size() > 7 && nm.substr(nm.size() - 7) == ".vsrel") {
                std::string fo = dir + nm.substr(0, nm.size() - 7) + ".lottie";
                render_file(entry.path().string(), fo);
            }
        }
        std::fprintf(stderr, "wrote %s/*.lottie\n", dir.c_str());
        return 0;
    }
    std::string out = (argc >= 3) ? argv[2] : std::string(argv[1]).substr(0, std::strlen(argv[1]) - 7) + ".lottie";
    render_file(argv[1], out);
    return 0;
}
