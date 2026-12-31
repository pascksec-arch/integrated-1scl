#include <Geode/utils/web.hpp>

struct SCLLevel {
    int id = 0;
    int position = 0;
    std::string name;
    std::string author;
    std::string verifier;
    double points = 0.0;
    bool legacy = false;

    bool operator==(const SCLLevel& other) const {
        return id == other.id && position == other.position;
    }
};

namespace Integrated1SCL {
    extern std::vector<SCLLevel> mainList;
    extern std::vector<SCLLevel> legacyList;
    extern bool loaded;

    // Points formula from the 1SCL website (js/score.js):
    //   score = 500 * (1 - log83(rank)), clamped to >= 0, 0 past rank 150.
    double scoreForRank(int rank);

    void loadList(
        geode::async::TaskHolder<geode::utils::web::WebResponse>&,
        geode::Function<void()>,
        geode::CopyableFunction<void(int)>
    );

    const SCLLevel* findById(int id);
}
