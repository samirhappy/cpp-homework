#include <algorithm>
#include <array>
#include <cmath>
#include <ctime>
#include <iostream>
#include <map>
#include <string>
#include <utility>
#include <vector>

struct SecretCode {
    std::array<int, 4> digits{};

    SecretCode() = default;

    explicit SecretCode(int value) {
        setFromInt(value);
    }

    void setFromInt(int value) {
        for (int idx = 0; idx < 4; ++idx) {
            int divisor = static_cast<int>(std::pow(10, 3 - idx));
            digits[idx] = (value / divisor) % 10;
        }
    }

    bool hasUniqueDigits() const {
        for (int i = 0; i < 4; ++i) {
            for (int j = i + 1; j < 4; ++j) {
                if (digits[i] == digits[j]) {
                    return false;
                }
            }
        }
        return true;
    }

    std::string str() const {
        std::string res;
        for (int idx = 0; idx < 4; ++idx) {
            res += std::to_string(digits[idx]);
        }
        return res;
    }

    bool operator==(const SecretCode& other) const {
        return digits == other.digits;
    }
};

int generateRandomNumber() {
    return std::rand() % 10000;
}

std::pair<int, int> evaluateGuess(const SecretCode& secret, const SecretCode& attempt) {
    int bulls = 0;
    int cows = 0;

    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            if (secret.digits[i] == attempt.digits[j]) {
                if (i == j) {
                    ++bulls;
                } else {
                    ++cows;
                }
            }
        }
    }
    return {bulls, cows};
}

class KnuthSolver {
public:
    std::vector<SecretCode> pool;
    SecretCode previousMove;

    KnuthSolver() {
        for (int val = 1023; val <= 9876; ++val) {
            SecretCode code(val);
            if (code.hasUniqueDigits()) {
                pool.push_back(code);
            }
        }
        previousMove = SecretCode(1234);
    }

    std::string nextGuess() {
        if (pool.empty()) {
            return "0000";
        }

        if (pool.size() <= 2) {
            previousMove = pool.front();
            return previousMove.str();
        }

        if (pool.size() == 4536) {
            previousMove = SecretCode(1234);
            return previousMove.str();
        }

        int minWorstCase = 10000;
        SecretCode optimalCode = pool.front();
        std::size_t limit = std::min(pool.size(), std::size_t(60));

        for (std::size_t i = 0; i < limit; ++i) {
            const auto& candidate = pool[i];
            std::map<std::pair<int, int>, int> distribution;

            for (const auto& target : pool) {
                auto score = evaluateGuess(candidate, target);
                distribution[score]++;
            }

            int worstCase = 0;
            for (const auto& entry : distribution) {
                if (entry.second > worstCase) {
                    worstCase = entry.second;
                }
            }

            if (worstCase < minWorstCase) {
                minWorstCase = worstCase;
                optimalCode = candidate;
            }
        }

        previousMove = optimalCode;
        return previousMove.str();
    }

    void prunePool(int bulls, int cows) {
        std::vector<SecretCode> remaining;
        for (const auto& item : pool) {
            auto score = evaluateGuess(previousMove, item);
            if (score.first == bulls && score.second == cows) {
                remaining.push_back(item);
            }
        }
        pool = std::move(remaining);
    }
};

void runSession() {
    KnuthSolver ai;

    SecretCode aiSecret(generateRandomNumber());
    while (!aiSecret.hasUniqueDigits()) {
        aiSecret.setFromInt(generateRandomNumber());
    }

    std::cout << "Bulls and cows game.\n";

    int turn = 1;
    bool playerWon = false;

    while (true) {
        std::cout << "Move " << turn << ". Your move: ";

        unsigned int rawInput = 0;
        if (!(std::cin >> rawInput)) {
            std::cout << "Invalid input. Try again.\n";
            std::cin.clear();
            while (std::cin.get() != '\n') {
            }
            continue;
        }

        if (rawInput < 1000 || rawInput > 9999) {
            std::cout << "Number must be in range [1000, 9999]. Try again.\n";
            continue;
        }

        SecretCode playerAttempt(static_cast<int>(rawInput));
        auto playerScore = evaluateGuess(aiSecret, playerAttempt);
        ++turn;

        if (playerScore.first == 4) {
            playerWon = true;
            std::cout << "User Win!\n";
        } else {
            std::cout << "Bulls: " << playerScore.first << " Cows: " << playerScore.second << '\n';
        }

        std::cout << "My move. Is it " << ai.nextGuess() << "? (y/n): ";
        while (true) {
            std::string reply;
            std::cin >> reply;

            if (reply == "y") {
                std::cout << "Bot win!\n";
                return;
            }
            if (reply == "n") {
                break;
            }
            std::cout << "Invalid response, please enter (y/n): ";
        }

        if (playerWon) {
            return;
        }

        int replyBulls = 0;
        int replyCows = 0;
        std::cout << "Bulls: ";
        std::cin >> replyBulls;
        std::cout << "Cows: ";
        std::cin >> replyCows;

        ai.prunePool(replyBulls, replyCows);

        if (ai.pool.empty()) {
            std::cout << "Error: Inconsistent bulls/cows feedback!\n";
            return;
        }

        ++turn;
    }
}

int main() {
    std::srand(static_cast<unsigned int>(std::time(nullptr)));
    runSession();
    return 0;
}