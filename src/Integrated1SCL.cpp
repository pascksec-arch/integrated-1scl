#include "Integrated1SCL.hpp"
#include <Geode/loader/Mod.hpp>
#include <Geode/utils/async.hpp>
#include <algorithm>
#include <cmath>

using namespace geode::prelude;

// 1SCL website data (same files the website loads in js/content.js).
static constexpr const char* kDataBase =
    "https://raw.githubusercontent.com/IconicTails/1SCL-Website/main/data";

std::vector<SCLLevel> Integrated1SCL::mainList;
std::vector<SCLLevel> Integrated1SCL::legacyList;
bool Integrated1SCL::loaded = false;

double Integrated1SCL::scoreForRank(int rank) {
    if (rank < 1 || rank > 150) return 0.0;
    double score = 500.0 * (1.0 - std::log(static_cast<double>(rank)) / std::log(83.0));
    if (score < 0.0) score = 0.0;
    return std::round(score * 1000.0) / 1000.0;
}

static std::string getStringOr(matjson::Value& obj, const char* key, std::string fallback = "") {
    auto v = obj.get<std::string>(key);
    return v.isOk() ? v.unwrap() : fallback;
}

// Runs on a background thread (async runtime): fetch all level details
// concurrently, then hand the result back to the caller.
static arc::Future<std::vector<SCLLevel>> fetchListFile(std::string file, bool legacy) {
    auto res = co_await web::WebRequest().get(fmt::format("{}/{}", kDataBase, file));
    std::vector<SCLLevel> result;
    if (!res.ok()) co_return result;

    auto json = res.json();
    if (!json.isOk()) co_return result;

    auto arr = json.unwrap().asArray();
    if (arr.isErr()) co_return result;

    for (auto& entry : arr.unwrap()) {
        auto pathRes = entry.asString();
        if (pathRes.isErr()) continue;
        result.push_back({0, 0, pathRes.unwrap(), "", "", 0.0, legacy});
    }

    // Fetch each level's detail JSON, in rank order.
    int rank = 0;
    for (auto& level : result) {
        ++rank;
        level.position = rank;

        auto detailRes = co_await web::WebRequest().get(
            fmt::format("{}/{}.json", kDataBase, level.name)
        );
        if (!detailRes.ok()) continue;

        auto detailJson = detailRes.json();
        if (!detailJson.isOk()) continue;
        auto obj = detailJson.unwrap();

        auto id = obj.get<int>("id");
        if (id.isOk()) level.id = id.unwrap();

        level.author = getStringOr(obj, "author");
        level.verifier = getStringOr(obj, "verifier");
        level.name = getStringOr(obj, "name", level.name);
        level.points = Integrated1SCL::scoreForRank(rank);
    }

    result.erase(
        std::remove_if(result.begin(), result.end(), [](const SCLLevel& l) { return l.id == 0; }),
        result.end()
    );
    co_return result;
}

void Integrated1SCL::loadList(
    TaskHolder<web::WebResponse>& listener,
    Function<void()> success,
    CopyableFunction<void(int)> failure
) {
    // First request validates connectivity (same pattern as the original mod).
    listener.spawn(
        web::WebRequest().get(fmt::format("{}/_list.json", kDataBase)),
        [success = std::move(success), failure = std::move(failure)](web::WebResponse res) mutable {
            if (!res.ok()) return failure(res.code());

            async::spawn([success = std::move(success)]() mutable -> arc::Future<> {
                mainList = co_await fetchListFile("_list.json", false);

                legacyList.clear();
                if (Mod::get()->getSettingValue<bool>("include-legacy")) {
                    legacyList = co_await fetchListFile("_legacylist.json", true);
                }

                loaded = true;
                queueInMainThread([success = std::move(success)]() mutable {
                    success();
                });
                co_return;
            });
        }
    );
}

const SCLLevel* Integrated1SCL::findById(int id) {
    for (auto& level : mainList) if (level.id == id) return &level;
    for (auto& level : legacyList) if (level.id == id) return &level;
    return nullptr;
}
