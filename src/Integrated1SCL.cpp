#include "Integrated1SCL.hpp"
#include <Geode/utils/async.hpp>
#include <cmath>

using namespace geode::prelude;

// 1SCL website data (same files the website loads in js/content.js).
// _list.json / _legacylist.json contain level paths in rank order;
// each data/<Path>.json contains { id, name, author, verifier, ... }.
static constexpr const char* kDataBase =
    "https://raw.githubusercontent.com/IconicTails/1SCL-Website/main/data";

std::vector<SCLLevel> Integrated1SCL::mainList;
std::vector<SCLLevel> Integrated1SCL::legacyList;
bool Integrated1SCL::loaded = false;

double Integrated1SCL::scoreForRank(int rank) {
    if (rank < 1 || rank > 150) return 0.0;
    double score = 500.0 * (1.0 - std::log(static_cast<double>(rank)) / std::log(83.0));
    if (score < 0.0) score = 0.0;
    // Website rounds to 3 decimal places.
    return std::round(score * 1000.0) / 1000.0;
}

static std::string getStringOr(matjson::Value& obj, const char* key, std::string fallback = "") {
    auto v = obj.get<std::string>(key);
    return v.isOk() ? v.unwrap() : fallback;
}

static arc::Future<SCLLevel> fetchLevel(std::string path, int rank, bool legacy) {
    SCLLevel level;
    level.position = rank;
    level.legacy = legacy;

    auto res = co_await web::WebRequest().get(fmt::format("{}/{}.json", kDataBase, path));
    if (!res.ok()) co_return level;

    auto json = res.json();
    if (!json.isOk()) co_return level;
    auto obj = json.unwrap();

    auto id = obj.get<int>("id");
    if (id.isOk()) level.id = id.unwrap();

    level.name = getStringOr(obj, "name", path);
    level.author = getStringOr(obj, "author");
    level.verifier = getStringOr(obj, "verifier");
    level.points = Integrated1SCL::scoreForRank(rank);
    co_return level;
}

static arc::Future<std::vector<SCLLevel>> fetchListFile(std::string file, bool legacy) {
    std::vector<SCLLevel> result;

    auto res = co_await web::WebRequest().get(fmt::format("{}/{}", kDataBase, file));
    if (!res.ok()) co_return result;

    auto json = res.json();
    if (!json.isOk()) co_return result;

    int rank = 0;
    for (auto& entry : json.unwrap()) {
        auto path = entry.asString();
        if (!path) continue;
        ++rank;
        auto level = co_await fetchLevel(*path, rank, legacy);
        if (level.id != 0) result.push_back(std::move(level));
    }
    co_return result;
}

void Integrated1SCL::loadList(
    TaskHolder<web::WebResponse>& listener,
    Function<void()> success,
    CopyableFunction<void(int)> failure
) {
    // Kick off with the main list file so we can report HTTP failures
    // the same way the original mod did.
    listener.spawn(
        web::WebRequest().get(fmt::format("{}/_list.json", kDataBase)),
        [success = std::move(success), failure = std::move(failure)](web::WebResponse res) mutable {
            if (!res.ok()) return failure(res.code());

            async::spawn([] -> arc::Future<> {
                mainList = co_await fetchListFile("_list.json", false);

                legacyList.clear();
                if (Mod::get()->getSettingValue<bool>("include-legacy")) {
                    legacyList = co_await fetchListFile("_legacylist.json", true);
                }

                loaded = true;
                co_return;
            }, [success = std::move(success)] {
                success();
            });
        }
    );
}

const SCLLevel* Integrated1SCL::findById(int id) {
    for (auto& level : mainList) {
        if (level.id == id) return &level;
    }
    for (auto& level : legacyList) {
        if (level.id == id) return &level;
    }
    return nullptr;
}
