#pragma once
#include <cstdint>
#include <array>
#include <string>

namespace Kojiro {

// ---------- Bitboard helpers (assumed from your core) ----------
inline void set_bit(uint64_t& bb, int sq)  { bb |=  (1ull << sq); }
inline void clear_bit(uint64_t& bb, int sq){ bb &= ~(1ull << sq); }
inline bool test_bit(uint64_t bb, int sq)  { return (bb >> sq) & 1ull; }

extern const uint64_t not_A_file;
extern const uint64_t not_H_file;
extern uint64_t king_attacks[64];

uint64_t mask_king_attacks(int sq);
void init_king_attacks();

// ---------- Behavior / tactical enums ----------
enum class KingBehavior : uint8_t {
    Balanced = 0,
    Aggressive,   // prefers closing distance to enemy king / threats
    Defensive,    // prefers retreating toward own back rank & castled squares
    Cautious,     // avoids squares adjacent to enemy attacks
    Flanking      // prefers lateral movement (files) over vertical
};

struct TacticalData {
    uint64_t enemy_attacks   = 0;   // squares attacked by enemy pieces
    uint64_t enemy_king_bb   = 0;   // enemy king square
    uint64_t friendly_king_bb= 0;   // own king square (origin)
    uint64_t own_pawns       = 0;
    uint64_t enemy_pawns     = 0;
    uint64_t occupancy       = 0;   // all pieces (for path blocking)
    int      enemy_piece_count = 0;
    int      friendly_piece_count = 0;
    int      material_balance = 0;  // >0 means we are ahead
};

struct HealthData {
    int hp         = 100;  // 0..100
    int max_hp     = 100;
    int damage_taken = 0;  // cumulative
    bool in_check  = false;

    float ratio() const {
        return max_hp > 0 ? static_cast<float>(hp) / max_hp : 0.f;
    }
};

// ---------- King class ----------
class King {
public:
    explicit King(int square = 4,
                  KingBehavior behavior = KingBehavior::Balanced);

    // Core geometry
    static uint64_t mask_king_attacks(int sq);
    static void     init_king_attacks();

    // Behavior / data accessors
    void set_behavior(KingBehavior b) { behavior_ = b; }
    KingBehavior behavior() const     { return behavior_; }

    HealthData&  health()   { return health_; }
    const HealthData& health() const { return health_; }

    TacticalData& tactical() { return tactical_; }
    const TacticalData& tactical() const { return tactical_; }

    int  square() const { return square_; }
    void set_square(int sq) {
        square_ = (sq >= 0 && sq < 64) ? sq : 0;
        tactical_.friendly_king_bb = 1ull << square_;
    }

    /// Raw attack mask from the current square (ignores behavior).
    uint64_t raw_attacks() const;

    /// Mask filtered by occupancy + behavior + health + tactical context.
    /// This is what game logic should actually use to move the king.
    uint64_t legal_attacks() const;

    /// Pick the "best" destination square according to behavior/health/tactics.
    /// Returns -1 if no move is available.
    int choose_move_square() const;

    /// Apply damage — updates health and may flip behavior automatically.
    void apply_damage(int amount);

private:
    int          square_;
    KingBehavior behavior_;
    HealthData   health_;
    TacticalData tactical_;

    // Behavior-specific scoring for a candidate destination square.
    int score_square(int dest) const;

    // Behavior-specific attack mask modifiers.
    uint64_t filter_aggressive(uint64_t attacks) const;
    uint64_t filter_defensive (uint64_t attacks) const;
    uint64_t filter_cautious  (uint64_t attacks) const;
    uint64_t filter_flanking  (uint64_t attacks) const;

    // Health-driven modulation.
    uint64_t apply_health_modulation(uint64_t attacks) const;

    // Tactical filtering (blocking, check avoidance).
    uint64_t apply_tactical_filter(uint64_t attacks) const;
};

} // namespace Kojiro
