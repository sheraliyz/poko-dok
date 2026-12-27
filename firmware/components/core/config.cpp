// Pult sozlamalari: tugmalar va ularning ssenariylari.
#include <cmath>
#include <set>

#include "engine.h"
#include "json.h"

namespace poko {

Config Config::defaults() {
    Config c;
    // META+B DeX da brauzerni ochadi, CTRL+L manzil qatoriga oʻtadi. S22 da sinab, kerak boʻlsa
    // pult sozlamalaridan boshqa usul tanlanadi.
    c.actions = {
        {"youtube", "YouTube", true,
         {"key META+B", "wait 1800", "key CTRL+L", "wait 300", "text youtube.com", "key ENTER"}},
        {"browser", "Brauzer", true, {"key META+B"}},
        {"files", "Fayllar", true, {"key META", "wait 900", "text my files", "wait 700", "key ENTER"}},
        {"yt_search", "YouTube qidiruvi", false,
         {"key META+B", "wait 1500", "key CTRL+L", "wait 300", "text youtube.com/results?search_query=", "url {q}",
          "key ENTER"}},
        {"back10", "10 soniya orqaga", false, {"key J"}},
        {"fwd10", "10 soniya oldinga", false, {"key L"}},
        {"full", "Toʻliq ekran", false, {"key F"}},
        {"home", "Bosh ekran", false, {"key META+ENTER"}},
        {"back", "Orqaga", false, {"media BACK"}},
        {"apps", "Ochiq ilovalar", false, {"key META+TAB"}},
    };
    return c;
}

const Action *Config::find(const std::string &id) const {
    for (const Action &a : actions)
        if (a.id == id) return &a;
    return nullptr;
}

static std::string print(cJSON *j) {
    char *s = cJSON_PrintUnformatted(j);
    std::string o = s ? s : "";
    cJSON_free(s);
    cJSON_Delete(j);
    return o;
}

std::string Config::toJson() const {
    cJSON *r = cJSON_CreateObject();
    cJSON_AddStringToObject(r, "name", name.c_str());
    cJSON_AddNumberToObject(r, "speed", std::round(speed * 100) / 100.0);
    cJSON_AddBoolToObject(r, "natural", natural);
    cJSON *list = cJSON_AddArrayToObject(r, "actions");
    for (const Action &a : actions) {
        cJSON *o = cJSON_CreateObject();
        cJSON_AddStringToObject(o, "id", a.id.c_str());
        cJSON_AddStringToObject(o, "name", a.name.c_str());
        cJSON_AddBoolToObject(o, "show", a.show);
        cJSON *st = cJSON_AddArrayToObject(o, "steps");
        for (const std::string &s : a.steps) cJSON_AddItemToArray(st, cJSON_CreateString(s.c_str()));
        cJSON_AddItemToArray(list, o);
    }
    return print(r);
}

static bool goodId(const std::string &s) {
    if (s.empty() || s.size() > 24) return false;
    for (char c : s)
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_')) return false;
    return true;
}

bool Config::fromJson(const std::string &json, Config &out, std::string &err) {
    cJSON *r = parseJson(json.data(), json.size());
    if (!cJSON_IsObject(r)) { cJSON_Delete(r); err = "sozlama buzuq"; return false; }
    Config c;
    std::set<std::string> ids;
    bool ok = true;
    auto bad = [&](const std::string &m) { err = m; ok = false; };

    const cJSON *n = cJSON_GetObjectItemCaseSensitive(r, "name");
    if (cJSON_IsString(n) && *n->valuestring) c.name = std::string(n->valuestring).substr(0, 48);
    const cJSON *sp = cJSON_GetObjectItemCaseSensitive(r, "speed");
    if (cJSON_IsNumber(sp) && sp->valuedouble >= 0.3 && sp->valuedouble <= 6) c.speed = static_cast<float>(sp->valuedouble);
    const cJSON *nat = cJSON_GetObjectItemCaseSensitive(r, "natural");
    if (cJSON_IsBool(nat)) c.natural = cJSON_IsTrue(nat);

    const cJSON *list = cJSON_GetObjectItemCaseSensitive(r, "actions"), *a;
    if (!cJSON_IsArray(list) || cJSON_GetArraySize(list) > 32) bad("tugmalar roʻyxati buzuq yoki 32 tadan koʻp");
    if (ok) cJSON_ArrayForEach(a, list) {
        Action x;
        const cJSON *id = cJSON_GetObjectItemCaseSensitive(a, "id"), *nm = cJSON_GetObjectItemCaseSensitive(a, "name"),
                    *st = cJSON_GetObjectItemCaseSensitive(a, "steps"), *s;
        if (!cJSON_IsString(id) || !goodId(id->valuestring)) { bad("tugma belgisi (id) notoʻgʻri"); break; }
        x.id = id->valuestring;
        if (!ids.insert(x.id).second) { bad("«" + x.id + "» ikki marta yozilgan"); break; }
        if (!cJSON_IsString(nm) || !*nm->valuestring || std::string(nm->valuestring).size() > 60) { bad("«" + x.id + "» tugmasining nomi boʻsh yoki uzun"); break; }
        x.name = nm->valuestring;
        x.show = cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(a, "show"));
        if (!cJSON_IsArray(st)) { bad("«" + x.name + "»: qadamlar yoʻq"); break; }
        cJSON_ArrayForEach(s, st) if (cJSON_IsString(s)) x.steps.push_back(s->valuestring);
        std::vector<Step> parsed;
        std::string e;
        if (!parseScript(x.steps, parsed, e)) { bad("«" + x.name + "», " + e); break; }
        c.actions.push_back(std::move(x));
    }
    cJSON_Delete(r);
    if (!ok) return false;
    out = std::move(c);
    return true;
}

}  // namespace poko
