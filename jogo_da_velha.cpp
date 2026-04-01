#include <iostream>
#include <random>
#include <thread>
#include <array>
#include <mutex>
#include <condition_variable>

// Classe TicTacToe
class TicTacToe {
private:
    std::array<std::array<char, 3>, 3> board;
    char current_player;
    bool game_over;
    char winner;

    // Ferramentas de Sincronização
    std::mutex mtx;
    std::condition_variable cv;

public:
    TicTacToe() {
        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                board[i][j] = ' ';
            }
        }
        winner = '-';
        game_over = false;
        
        // Sorteia jogador inicial
        static std::mt19937 sorteiaJogador(static_cast<unsigned int>(time(0)));
        static std::uniform_int_distribution<int> distr(0, 1);
        current_player = (distr(sorteiaJogador) == 0) ? 'X' : 'O';
    }

    void display_board() {
        // A limpeza de tela e exibição devem ser atômicas para evitar flickering ou texto quebrado
        std::system("clear");
        for (int i = 0; i < 3; i++) {
            std::cout << board[i][0] << "|" << board[i][1] << "|" << board[i][2] << std::endl;
            if (i != 2) std::cout << "-----" << std::endl;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
    }

    // Método para os jogadores esperarem seu turno
    void wait_turn(char player_symbol) {
        std::unique_lock<std::mutex> lock(mtx);
        cv.wait(lock, [this, player_symbol] { 
            return current_player == player_symbol || game_over; 
        });
    }

    bool make_move(char player, int row, int col) {
        std::lock_guard<std::mutex> lock(mtx);
        
        if (game_over) return true;

        if (board[row][col] == ' ') {
            board[row][col] = player;
            display_board();
            
            if (check_win(player)) {
                winner = player;
                game_over = true;
            } else if (check_draw()) {
                winner = 'D';
                game_over = true;
            }

            // Alterna o turno
            current_player = (player == 'X') ? 'O' : 'X';
            
            // Notifica a outra thread que o turno mudou
            cv.notify_all();
            return true;
        }
        return false;
    }

    bool check_win(char player) {
        for (int i = 0; i < 3; i++) {
            if (player == board[i][0] && player == board[i][1] && player == board[i][2]) return true;
            if (player == board[0][i] && player == board[1][i] && player == board[2][i]) return true;
        }
        if (player == board[0][0] && player == board[1][1] && player == board[2][2]) return true;
        if (player == board[0][2] && player == board[1][1] && player == board[2][0]) return true;
        return false;
    }

    bool check_draw() {
        for (auto& row : board) {
            for (char cell : row) {
                if (cell == ' ') return false;
            }
        }
        return true;
    }

    char get_winner() {
        std::lock_guard<std::mutex> lock(mtx);
        return winner;
    }

    bool is_game_over() {
        std::lock_guard<std::mutex> lock(mtx);
        return game_over;
    }
};

// Classe Player
class Player {
private:
    TicTacToe& game;
    char symbol;
    std::string strategy;

public:
    Player(TicTacToe& g, char s, std::string strat) 
        : game(g), symbol(s), strategy(strat) {}

    void play() {
        while (!game.is_game_over()) {
            // 1. Espera a vez deste símbolo
            game.wait_turn(symbol);
            
            // 2. Se o jogo acabou enquanto esperava, sai do loop
            if (game.is_game_over()) break;

            // 3. Executa a estratégia
            if (strategy == "sequential") {
                play_sequential();
            } else {
                play_random();
            }
        }
    }

private:
    void play_sequential() {
        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                if (game.make_move(symbol, i, j)) return;
            }
        }
    }

    void play_random() {
        static std::random_device rd;
        static std::mt19937 gen(rd());
        static std::uniform_int_distribution<> distr(0, 2);
        bool move_made = false;
        while (!move_made && !game.is_game_over()) {
            int l = distr(gen);
            int c = distr(gen);
            move_made = game.make_move(symbol, l, c);
        }
    }
};

int main() {
    TicTacToe tabuleiro;
    
    Player X(tabuleiro, 'X', "sequential");
    Player O(tabuleiro, 'O', "random");

    std::thread Jogador1(&Player::play, &X);
    std::thread Jogador2(&Player::play, &O);

    Jogador1.join();
    Jogador2.join();

    tabuleiro.display_board(); // Exibição final
    char vencedor = tabuleiro.get_winner();
    if (vencedor == 'D') {
        std::cout << "Empate!\n";
    } else {
        std::cout << "Vencedor: " << vencedor << "\n";
    }

    return 0;
}