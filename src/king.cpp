#include "king.h"
#include <algorithm>
#include <cmath>

namespace Kojiro {

// Assumed globals from your board file:
// const uint64_t not_A_file = 0xFEFEFEFEFEFEFEFEull;
// const uint64_t not_H_file = 0x7F7F7F7F7F7F7F7Full;

uint64_t king_attacks[64];

uint64_t mask_king_attacks(int sq) {
    return King::mask_king_attacks(sq);
}

void init_king_attacks() {
    King::init_king_attacks();
}

// =====================================================================
// 1. Pure geometry — behavior-free attack masks (your original code)
// =====================================================================
uint64_t King::mask_king_attacks(int sq) {
    if (sq < 0 || sq >= 64)
        return 0;

    uint64_t attacks = 0;
    int file = sq & 7;
    int rank = sq >> 3;

    for (int dr = -1; dr <= 1; ++dr) {
        for (int df = -1; df <= 1; ++df) {
            if (dr == 0 && df == 0)
                continue;

            int new_file = file + df;
            int new_rank = rank + dr;
            if (new_file >= 0 && new_file < 8 &&
                new_rank >= 0 && new_rank < 8)
                set_bit(attacks, new_rank * 8 + new_file);
        }
    }
    return attacks;
}

void King::init_king_attacks() {
    for (int sq = 0; sq < 64; ++sq)
        king_attacks[sq] = mask_king_attacks(sq);
}

// =====================================================================
// 2. King class construction
// =====================================================================
King::King(int square, KingBehavior behavior)
    : square_(square), behavior_(behavior) {
    if (square_ < 0 || square_ >= 64)
        square_ = 0;
    tactical_.friendly_king_bb = 1ull << square_;
}

uint64_t King::raw_attacks() const {
    return mask_king_attacks(square_);
}

// =====================================================================
// 3. Behavior pieces — filter the raw attack mask per tactical role
// =====================================================================

// Aggressive: keep squares that reduce distance to the enemy king
// (or that rank high when we're ahead in material / health).
uint64_t King::filter_aggressive(uint64_t attacks) const {
    if (tactical_.enemy_king_bb == 0) return attacks; // no target

    int enemy_sq = __builtin_ctzll(tactical_.enemy_king_bb);
    int ex = enemy_sq % 8, ey = enemy_sq / 8;

    uint64_t kept = attacks;
    uint64_t it = attacks;
    while (it) {
        int s = __builtin_ctzll(it);
        it &= it - 1;
        int sx = s % 8, sy = s / 8;

        int cur_dist = std::abs((square_ % 8) - ex) + std::abs((square_ / 8) - ey);
        int new_dist = std::abs(sx - ex) + std::abs(sy - ey);

        // Drop squares that increase distance unless we're low on health.
        if (new_dist > cur_dist && health_.ratio() > 0.4f)
            clear_bit(kept, s);
    }
    return kept;
}

// Defensive: pull toward our own back rank and away from enemy attacks.
uint64_t King::filter_defensive(uint64_t attacks) const {
    uint64_t kept = attacks;
    uint64_t it = attacks;
    while (it) {
        int s = __builtin_ctzll(it);
        it &= it - 1;

        int origin = tactical_.friendly_king_bb
            ? __builtin_ctzll(tactical_.friendly_king_bb)
            : square_;
        int origin_rank = origin / 8;
        int rank = s / 8;
        int cur_rank = square_ / 8;
        bool moving_away_from_origin =
            std::abs(rank - origin_rank) > std::abs(cur_rank - origin_rank);
        if (moving_away_from_origin && health_.ratio() < 0.5f)
            clear_bit(kept, s);
    }
    return kept;
}

// Cautious: never step onto or next to an enemy-attacked square.
uint64_t King::filter_cautious(uint64_t attacks) const {
    uint64_t danger = tactical_.enemy_attacks;
    // Expand danger by 1 ring (king adjacency).
    uint64_t ring = 0;
    uint64_t it = danger;
    while (it) {
        int s = __builtin_ctzll(it);
        it &= it - 1;
        ring |= king_attacks[s];
    }
    return attacks & ~ring;
}

// Flanking: prefer lateral (same rank) moves; drop pure vertical moves when
// health is good and we want to create space.
uint64_t King::filter_flanking(uint64_t attacks) const {
    uint64_t kept = attacks;
    uint64_t it = attacks;
    int cur_rank = square_ / 8;
    while (it) {
        int s = __builtin_ctzll(it);
        it &= it - 1;
        if (s / 8 != cur_rank && health_.ratio() > 0.6f)
            clear_bit(kept, s);
    }
    return kept;
}

// =====================================================================
// 4. Health modulation
// =====================================================================
uint64_t King::apply_health_modulation(uint64_t attacks) const {
    float r = health_.ratio();

    // Low health → drop any square adjacent to enemy attacks (survival first).
    if (r < 0.35f)
        return filter_cautious(attacks);

    // Medium health → drop squares occupied by our own pieces (already in
    // tactical filter, but harmless here).
    if (r < 0.6f) {
        uint64_t own_blockers = tactical_.own_pawns |
                                tactical_.friendly_king_bb;
        return attacks & ~own_blockers;
    }

    // Healthy → no additional filtering.
    return attacks;
}

// =====================================================================
// 5. Tactical filter (occupancy + check handling)
// =====================================================================
uint64_t King::apply_tactical_filter(uint64_t attacks) const {
    // Remove squares occupied by friendly pieces (cannot capture own).
    uint64_t friendly = tactical_.own_pawns | tactical_.friendly_king_bb;
    attacks &= ~friendly;

    // A king may never move onto an enemy-attacked square, including while
    // escaping check.
    attacks &= ~tactical_.enemy_attacks;

    return attacks;
}

// =====================================================================
// 6. Legal attack mask — full pipeline
// =====================================================================
uint64_t King::legal_attacks() const {
    uint64_t attacks = raw_attacks();

    // 1) Tactical safety first (never ignore occupancy / check).
    attacks = apply_tactical_filter(attacks);

    // 2) Behavior shaping.
    switch (behavior_) {
        case KingBehavior::Aggressive: attacks = filter_aggressive(attacks); break;
        case KingBehavior::Defensive:  attacks = filter_defensive(attacks);  break;
        case KingBehavior::Cautious:   attacks = filter_cautious(attacks);   break;
        case KingBehavior::Flanking:   attacks = filter_flanking(attacks);   break;
        case KingBehavior::Balanced:   /* no extra filter */                 break;
    }

    // 3) Health modulation on top of behavior.
    attacks = apply_health_modulation(attacks);

    return attacks;
}

// =====================================================================
// 7. Move selection — pick best-scoring destination
// =====================================================================
int King::score_square(int dest) const {
    int score = 0;
    int sx = dest % 8, sy = dest / 8;

    // Safety: penalize proximity to enemy attacks
    if (test_bit(tactical_.enemy_attacks, dest)) score -= 50;
    score += 5 * (1 - (__builtin_popcountll(
        tactical_.enemy_attacks & king_attacks[dest]) / 8)); // fewer adjacent threats = better

    // Behavior-driven scoring
    switch (behavior_) {
        case KingBehavior::Aggressive: {
            if (tactical_.enemy_king_bb) {
                int es = __builtin_ctzll(tactical_.enemy_king_bb);
                int d  = std::abs(sx - es % 8) + std::abs(sy - es / 8);
                score += 20 - 3 * d;
            }
            score += tactical_.material_balance > 0 ? 10 : -5;
            break;
        }
        case KingBehavior::Defensive: {
            // closer to own edge rank is safer
            int edge = std::min(sy, 7 - sy);
            score += 10 * (1 - edge / 4);
            score += (int)(health_.ratio() * 10);
            break;
        }
        case KingBehavior::Cautious: {
            score += 15; // already filtered — reward staying safe
            break;
        }
        case KingBehavior::Flanking: {
            score += (sy == square_ / 8) ? 10 : 0; // lateral preference
            break;
        }
        case KingBehavior::Balanced: {
            score += test_bit(tactical_.own_pawns, dest) ? -20 : 0;
            score += 2; // slight positive default
            break;
        }
    }

    // Health-driven: when hurt, reward distance from enemy king
    if (health_.ratio() < 0.4f && tactical_.enemy_king_bb) {
        int es = __builtin_ctzll(tactical_.enemy_king_bb);
        int d  = std::abs(sx - es % 8) + std::abs(sy - es / 8);
        score += 2 * d;
    }

    return score;
}

int King::choose_move_square() const {
    uint64_t legal = legal_attacks();
    if (!legal) return -1;

    int best = -1, best_score = -1000000;
    uint64_t it = legal;
    while (it) {
        int s = __builtin_ctzll(it);
        it &= it - 1;
        int sc = score_square(s);
        if (sc > best_score) { best_score = sc; best = s; }
    }
    return best;
}

// =====================================================================
// 8. Health integration
// =====================================================================
void King::apply_damage(int amount) {
    if (amount <= 0)
        return;

    health_.hp = std::max(0, health_.hp - amount);
    health_.damage_taken += amount;

    // Auto-shift behavior based on health (only if not explicitly overridden
    // — here we treat explicit set_behavior as "current intent" and only
    // escalate to Cautious when critically hurt).
    if (health_.ratio() < 0.25f && behavior_ != KingBehavior::Cautious)
        behavior_ = KingBehavior::Cautious;
}

} // namespace Kojiro
