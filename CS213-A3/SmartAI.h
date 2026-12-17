#pragma once

#include "BoardGame_Framework.h"

#include <algorithm>
#include <optional>
#include <string>
#include <utility>
#include <vector>

/**
 * @brief Shared engine for every Smart AI player in the collection.
 *
 * It runs a depth-limited alpha-beta search over the board's own rule methods
 * (clone / update_board / get_valid_moves), so each game only has to supply:
 *   - opponent_of()  : the other player's symbol
 *   - is_win_for()   : did `symbol` win on this board?
 *   - is_full()      : is the position exhausted (a draw)?
 *   - evaluate()     : a static score of the position from `me`'s point of view
 *   - order_moves()  : optional move ordering, which makes pruning stronger
 *
 * Three properties hold no matter what a subclass returns:
 *   1. It terminates: the search stops at max_depth and also at a hard node
 *      budget, so one move is always a bounded amount of work.
 *   2. It never plays an illegal move: the chosen move comes from
 *      get_valid_moves() on the real board and is re-checked against that list.
 *   3. It always returns a move when one exists: if the search produces
 *      nothing usable it falls back to the first legal move.
 */
namespace bgf {

    template <typename T>
    class SmartAI : public Player<T> {
    public:
        static constexpr int WIN_SCORE = 1000000;

    protected:
        int max_depth;
        long long node_budget;
        mutable long long nodes_visited = 0;
        mutable bool budget_exhausted = false;

        // --- hooks every game fills in -------------------------------------
        virtual T opponent_of(T symbol) const = 0;

        virtual bool is_win_for(const Board<T>& board, T symbol) const {
            Player<T> probe("probe", symbol, PlayerType::AI);
            return board.is_win(probe);
        }

        virtual bool is_full(const Board<T>& board) const {
            return board.get_valid_moves(this->symbol).empty();
        }

        virtual int evaluate(const Board<T>& board, T me) const = 0;

        virtual std::vector<Move<T>> order_moves(std::vector<Move<T>> moves) const {
            return moves;
        }

        /**
         * @brief Optional tie-breaker used only at the root, between moves whose
         * searched value is identical. It can never make the AI pick a worse
         * move; it only decides between moves the search rates the same.
         */
        virtual int root_tie_break(const Board<T>& board, T me) const {
            (void)board;
            (void)me;
            return 0;
        }

        // -------------------------------------------------------------------
        /**
         * @brief Alpha-beta search. `turn` is the symbol that moves on `board`.
         * Returns a value from this player's point of view.
         *
         * Terminal positions are detected right where a move is applied, so
         * "who just moved" is never guessed: that is the player being scored.
         */
        int alphabeta(const Board<T>& board, int depth, int alpha, int beta, T turn) const {
            ++nodes_visited;
            if (nodes_visited > node_budget) {
                budget_exhausted = true;
                return evaluate(board, this->symbol);
            }

            std::vector<Move<T>> moves = board.get_valid_moves(turn);
            if (moves.empty() || is_full(board)) return evaluate(board, this->symbol);
            moves = order_moves(std::move(moves));

            const bool maximising = (turn == this->symbol);
            const int ply = max_depth - depth;   // 1 = this move ends the game now
            int best = maximising ? -WIN_SCORE : WIN_SCORE;
            bool any = false;
            T opponent = opponent_of(turn);

            for (const Move<T>& move : moves) {
                std::unique_ptr<Board<T>> child = board.clone();
                if (!child) break;
                if (!child->update_board(move)) continue;

                int value;
                if (is_win_for(*child, turn)) {
                    // Prefer winning as soon as possible (and losing as late as possible).
                    value = maximising ? WIN_SCORE - ply : -WIN_SCORE + ply;
                }
                else if (depth - 1 <= 0 || is_full(*child)) {
                    value = evaluate(*child, this->symbol);
                }
                else {
                    value = alphabeta(*child, depth - 1, alpha, beta, opponent);
                }

                any = true;
                if (maximising) {
                    best = std::max(best, value);
                    alpha = std::max(alpha, best);
                }
                else {
                    best = std::min(best, value);
                    beta = std::min(beta, best);
                }
                if (beta <= alpha) break;       // this branch cannot change the result
                if (budget_exhausted) break;    // stop cleanly instead of overrunning
            }

            if (!any) return evaluate(board, this->symbol);
            return best;
        }

    public:
        SmartAI(std::string name, T symbol, int depth = 4, long long budget = 400000)
            : Player<T>(name, symbol, PlayerType::AI),
              max_depth(depth), node_budget(budget) {}

        std::optional<Move<T>> choose_move() override {
            const Board<T>* board = this->get_board_ptr();
            if (!board) return std::nullopt;

            std::vector<Move<T>> moves = board->get_valid_moves(this->symbol);
            if (moves.empty()) return std::nullopt;

            nodes_visited = 0;
            budget_exhausted = false;

            moves = order_moves(std::move(moves));

            std::optional<Move<T>> best_move = moves.front();
            int best_value = -WIN_SCORE - 1;
            int best_tie = -1000000;

            T opponent = opponent_of(this->symbol);

            // An immediate win is always taken: it is the one move that cannot
            // be beaten by anything the opponent does next.
            for (const Move<T>& move : moves) {
                std::unique_ptr<Board<T>> child = board->clone();
                if (!child) break;
                if (!child->update_board(move)) continue;
                if (is_win_for(*child, this->symbol)) return move;
            }

            for (const Move<T>& move : moves) {
                std::unique_ptr<Board<T>> child = board->clone();
                if (!child) break;
                if (!child->update_board(move)) continue;

                int value;
                if (is_win_for(*child, this->symbol)) {
                    value = WIN_SCORE;
                }
                else if (is_full(*child) || max_depth <= 1) {
                    value = evaluate(*child, this->symbol);
                }
                else {
                    value = alphabeta(*child, max_depth - 1, -WIN_SCORE, WIN_SCORE, opponent);
                }

                int tie = root_tie_break(*child, this->symbol);
                if (value > best_value || (value == best_value && tie > best_tie)) {
                    best_value = value;
                    best_tie = tie;
                    best_move = move;
                }
                if (best_value > WIN_SCORE - 100) break;  // a forced win is already found
            }

            // Safety net: only ever return a move the real board accepts.
            if (best_move) {
                for (const Move<T>& legal : moves) {
                    if (legal.get_x() == best_move->get_x() &&
                        legal.get_y() == best_move->get_y() &&
                        legal.get_symbol() == best_move->get_symbol()) {
                        return best_move;
                    }
                }
            }
            return moves.front();
        }

        int get_max_depth() const { return max_depth; }
        long long get_nodes_visited() const { return nodes_visited; }
    };

} // namespace bgf
