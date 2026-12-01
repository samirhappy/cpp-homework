#include <cstdlib>
#include <ctime>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

struct SecretCode {
    int digits[4];

    SecretCode() {
        for (int i = 0; i < 4; i++) {
            digits[i] = 0;
        }
    }

    SecretCode(int value) {
        setFromInt(value);
    }

    void setFromInt(int value) {
        digits[0] = (value / 1000) % 10;
        digits[1] = (value / 100) % 10;
        digits[2] = (value / 10) % 10;
        digits[3] = value % 10;
    }

    bool hasUniqueDigits() {
        for (int i = 0; i < 4; i++) {
            for (int j = i + 1; j < 4; j++) {
                if (digits[i] == digits[j]) {
                    return false;
                }
            }
        }
        return true;
    }

    std::string str() {
        std::string res = "";
        for (int i = 0; i < 4; i++) {
            res += std::to_string(digits[i]);
        }
        return res;
    }
};

int generateRandomNumber() {
    return 1000 + std::rand() % 9000;
}

std::pair<int, int> evaluateGuess(SecretCode secret, SecretCode attempt) {
    int bulls = 0;
    int cows = 0;

    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            if (secret.digits[i] == attempt.digits[j]) {
                if (i == j) {
                    bulls++;
                } else {
                    cows++;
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
        for (int val = 1023; val <= 9876; val++) {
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
            previousMove = pool[0];
            return previousMove.str();
        }

        if (pool.size() == 4536) {
            previousMove = SecretCode(1234);
            return previousMove.str();
        }

        int minWorstCase = 10000;
        SecretCode optimalCode = pool[0];

        int poolSize = pool.size();
        int limit = poolSize;
        if (limit > 60) {
            limit = 60;
        }

        for (int i = 0; i < limit; i++) {
            SecretCode candidate = pool[i];

            // Таблица 5x5 для подсчета исходов: counts[быки][коровы]
            int counts[5][5] = {};

            for (int j = 0; j < poolSize; j++) {
                std::pair<int, int> score = evaluateGuess(candidate, pool[j]);
                counts[score.first][score.second]++;
            }

            int worstCase = 0;
            for (int b = 0; b <= 4; b++) {
                for (int c = 0; c <= 4; c++) {
                    if (counts[b][c] > worstCase) {
                        worstCase = counts[b][c];
                    }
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
        int poolSize = pool.size();

        for (int i = 0; i < poolSize; i++) {
            std::pair<int, int> score = evaluateGuess(previousMove, pool[i]);
            if (score.first == bulls && score.second == cows) {
                remaining.push_back(pool[i]);
            }
        }

        pool = remaining;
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

        int rawInput = 0;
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

        SecretCode playerAttempt(rawInput);
        std::pair<int, int> playerScore = evaluateGuess(aiSecret, playerAttempt);
        turn++;

        if (playerScore.first == 4) {
            playerWon = true;
            std::cout << "User Win!\n";
        } else {
            std::cout << "Bulls: " << playerScore.first
                      << " Cows: " << playerScore.second << '\n';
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

        turn++;
    }
}

int main() {
    std::srand(std::time(0));
    runSession();
    return 0;
}