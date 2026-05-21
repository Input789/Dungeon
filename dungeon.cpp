#include <iostream>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <string>
using namespace std;

// ─── Costanti ────────────────────────────────────────────────────────────────
const int DIM       = 5;
const int PV_MAX    = 20;
const int PV_INIZIO = 20;

// Simboli delle celle
const char VUOTA   = 'E';
const char MOSTRO  = 'M';
const char POZIONE = 'P';
const char TRAPPOLA= 'T';
const char TORCIA  = 'X';

// ─── Variabili globali ────────────────────────────────────────────────────────
char dungeon[DIM][DIM];
bool visitato[DIM][DIM];
bool adiacente[DIM][DIM]; // celle illuminate dalla torcia

int playerR, playerC;
int pv;
int mosse;
int punteggio;
bool haTorcia;
int nemico_r, nemico_c;

// ─── Prototipi ────────────────────────────────────────────────────────────────
void  inizializzaDungeon();
void  stampaMappa();
bool  gestisciMossa(char dir);
void  applicaEffetto(int r, int c);
void  muoviNemico();
void  aggiornaAdiacente();
void  salvaClassifica(bool vittoria);
void  mostraClassifica();

// ─── inizializzaDungeon() ─────────────────────────────────────────────────────
void inizializzaDungeon() {
    // Riempi tutto con celle vuote
    for (int r = 0; r < DIM; r++)
        for (int c = 0; c < DIM; c++) {
            dungeon[r][c]    = VUOTA;
            visitato[r][c]   = false;
            adiacente[r][c]  = false;
        }

    // Raccoglie tutte le celle disponibili (escludi entrata e uscita)
    int celle_r[DIM * DIM], celle_c[DIM * DIM];
    int n = 0;
    for (int r = 0; r < DIM; r++)
        for (int c = 0; c < DIM; c++)
            if (!(r == 0 && c == 0) && !(r == 4 && c == 4)) {
                celle_r[n] = r;
                celle_c[n] = c;
                n++;
            }

    // Fisher-Yates shuffle sulle celle disponibili
    for (int i = n - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        swap(celle_r[i], celle_r[j]);
        swap(celle_c[i], celle_c[j]);
    }

    // Posiziona elementi: 4 mostri, 3 pozioni, 4 trappole, 1 torcia
    char elementi[] = {
        MOSTRO, MOSTRO, MOSTRO, MOSTRO,
        POZIONE, POZIONE, POZIONE,
        TRAPPOLA, TRAPPOLA, TRAPPOLA, TRAPPOLA,
        TORCIA
    };
    int n_elementi = 12;

    for (int i = 0; i < n_elementi && i < n; i++)
        dungeon[celle_r[i]][celle_c[i]] = elementi[i];

    // Stato giocatore
    playerR  = 0;
    playerC  = 0;
    pv       = PV_INIZIO;
    mosse    = 0;
    punteggio= 100;
    haTorcia = false;
    visitato[0][0] = true;

    // Nemico errante: posizione casuale, non sulla partenza
    do {
        nemico_r = rand() % DIM;
        nemico_c = rand() % DIM;
    } while (nemico_r == 0 && nemico_c == 0);
}

// ─── aggiornaAdiacente() ──────────────────────────────────────────────────────
void aggiornaAdiacente() {
    // Resetta
    for (int r = 0; r < DIM; r++)
        for (int c = 0; c < DIM; c++)
            adiacente[r][c] = false;

    if (!haTorcia) return;

    int dr[] = {-1, 1, 0, 0};
    int dc[] = { 0, 0,-1, 1};
    for (int d = 0; d < 4; d++) {
        int nr = playerR + dr[d];
        int nc = playerC + dc[d];
        if (nr >= 0 && nr < DIM && nc >= 0 && nc < DIM && !visitato[nr][nc])
            adiacente[nr][nc] = true;
    }
}

// ─── stampaMappa() ────────────────────────────────────────────────────────────
void stampaMappa() {
    cout << "\n";
    for (int r = 0; r < DIM; r++) {
        for (int c = 0; c < DIM; c++) {
            cout << "[ ";
            if (r == playerR && c == playerC) {
                cout << "@";
            } else if (r == nemico_r && c == nemico_c && visitato[r][c]) {
                cout << "!"; // nemico visibile solo in stanza visitata
            } else if (visitato[r][c]) {
                if (r == 4 && c == 4)       cout << "U";
                else if (dungeon[r][c] == VUOTA)    cout << ".";
                else                                 cout << dungeon[r][c];
            } else if (r == 4 && c == 4) {
                cout << "U"; // uscita sempre visibile
            } else if (adiacente[r][c]) {
                cout << dungeon[r][c]; // illuminata dalla torcia
            } else {
                cout << "?";
            }
            cout << " ]";
        }
        cout << "\n";
    }

    cout << "\nPV: " << pv << "/" << PV_MAX
         << "  |  Mosse: " << mosse
         << "  |  Punteggio: " << punteggio;
    if (haTorcia) cout << "  |  [Torcia attiva]";
    cout << "\n";

    // Legenda
    cout << "Legenda: @ = tu  M = Mostro  P = Pozione  T = Trappola"
            "  X = Torcia  ! = Nemico  . = Vuota  U = Uscita\n\n";
}

// ─── applicaEffetto() ─────────────────────────────────────────────────────────
void applicaEffetto(int r, int c) {
    // Uscita: nessun effetto qui, gestita nel main
    if (r == 4 && c == 4) return;

    char cella = dungeon[r][c];

    if (cella == MOSTRO) {
        pv        -= 6;
        punteggio -= 10;
        cout << ">> Mostro! Perdi 6 PV. (PV rimasti: " << pv << ")\n";
    } else if (cella == POZIONE) {
        int guadagno = min(5, PV_MAX - pv);
        pv += guadagno;
        cout << ">> Pozione! Recuperi " << guadagno << " PV. (PV: " << pv << ")\n";
    } else if (cella == TRAPPOLA) {
        pv        -= 3;
        punteggio -= 10;
        cout << ">> Trappola! Perdi 3 PV. (PV rimasti: " << pv << ")\n";
    } else if (cella == TORCIA) {
        haTorcia = true;
        cout << ">> Torcia raccolta! Le stanze adiacenti sono ora visibili.\n";
    } else {
        cout << ">> Stanza vuota.\n";
    }
}

// ─── gestisciMossa() ─────────────────────────────────────────────────────────
// Ritorna true se la mossa è valida (il turno avanza), false se rifiutata
bool gestisciMossa(char dir) {
    int nr = playerR, nc = playerC;

    if      (dir == 'N' || dir == 'n') nr--;
    else if (dir == 'S' || dir == 's') nr++;
    else if (dir == 'E' || dir == 'e') nc++;
    else if (dir == 'O' || dir == 'o') nc--;
    else {
        cout << "Comando non riconosciuto. Usa N, S, E, O.\n";
        return false;
    }

    // Validazione bordi
    if (nr < 0 || nr >= DIM || nc < 0 || nc >= DIM) {
        cout << "Non puoi uscire dalla griglia!\n";
        return false;
    }

    playerR = nr;
    playerC = nc;
    mosse++;
    punteggio -= 5;

    if (!visitato[nr][nc]) {
        visitato[nr][nc] = true;
        applicaEffetto(nr, nc);
    } else {
        cout << ">> Stanza gia' visitata.\n";
    }

    return true;
}

// ─── muoviNemico() ───────────────────────────────────────────────────────────
void muoviNemico() {
    int dr[] = {-1, 1, 0, 0};
    int dc[] = { 0, 0,-1, 1};

    // Raccoglie mosse valide
    int valid_r[4], valid_c[4];
    int nv = 0;
    for (int d = 0; d < 4; d++) {
        int nr = nemico_r + dr[d];
        int nc = nemico_c + dc[d];
        if (nr >= 0 && nr < DIM && nc >= 0 && nc < DIM) {
            valid_r[nv] = nr;
            valid_c[nv] = nc;
            nv++;
        }
    }

    if (nv > 0) {
        int scelta = rand() % nv;
        nemico_r = valid_r[scelta];
        nemico_c = valid_c[scelta];
    }

    // Attacca se nella stessa cella del giocatore
    if (nemico_r == playerR && nemico_c == playerC) {
        pv        -= 4;
        punteggio -= 10;
        cout << ">> Il nemico errante ti attacca! Perdi 4 PV. (PV: " << pv << ")\n";
    }
}

// ─── salvaClassifica() ───────────────────────────────────────────────────────
void salvaClassifica(bool vittoria) {
    // Legge le partite esistenti (max 3)
    const string FILE_CLASSIFICA = "classifica.txt";
    string righe[3];
    int n_righe = 0;

    ifstream fin(FILE_CLASSIFICA);
    if (fin.is_open()) {
        while (n_righe < 3 && getline(fin, righe[n_righe]))
            n_righe++;
        fin.close();
    }

    // Scrive la nuova in cima, mantiene max 3
    ofstream fout(FILE_CLASSIFICA);
    if (!fout.is_open()) return;

    string esito = vittoria ? "VITTORIA" : "SCONFITTA";
    int pts = max(0, punteggio);
    fout << esito << " | Punteggio: " << pts
         << " | Mosse: " << mosse
         << " | PV finali: " << pv << "\n";

    // Riscrive le precedenti (fino a 2)
    int da_copiare = (n_righe < 2) ? n_righe : 2;
    for (int i = 0; i < da_copiare; i++)
        fout << righe[i] << "\n";

    fout.close();
}

// ─── mostraClassifica() ──────────────────────────────────────────────────────
void mostraClassifica() {
    const string FILE_CLASSIFICA = "classifica.txt";
    ifstream fin(FILE_CLASSIFICA);
    if (!fin.is_open()) return;

    cout << "\n=== CLASSIFICA ULTIME PARTITE ===\n";
    string riga;
    int pos = 1;
    while (getline(fin, riga) && pos <= 3) {
        if (!riga.empty())
            cout << pos++ << ". " << riga << "\n";
    }
    fin.close();
    cout << "=================================\n";
}

// ─── main() ──────────────────────────────────────────────────────────────────
int main() {
    srand(static_cast<unsigned int>(time(nullptr)));

    cout << "╔══════════════════════════════╗\n";
    cout << "║      DUNGEON CRAWLER         ║\n";
    cout << "║  Raggiungi l'uscita (U)!     ║\n";
    cout << "╚══════════════════════════════╝\n";
    cout << "Comandi: N = Nord  S = Sud  E = Est  O = Ovest\n\n";

    bool giocaAnco = true;

    while (giocaAnco) {
        inizializzaDungeon();
        aggiornaAdiacente();

        bool gameOver  = false;
        bool vittoria  = false;

        while (!gameOver) {
            stampaMappa();

            cout << "Mossa: ";
            char dir;
            cin >> dir;

            bool mossaValida = gestisciMossa(dir);

            if (!mossaValida) continue; // turno non consumato

            // Controlla sconfitta per PV
            if (pv <= 0) {
                stampaMappa();
                cout << "\n*** SCONFITTA! Sei morto nel dungeon. ***\n";
                cout << "Mosse effettuate: " << mosse << "\n";
                gameOver = true;
                vittoria = false;
                continue;
            }

            // Controlla vittoria
            if (playerR == 4 && playerC == 4) {
                stampaMappa();
                cout << "\n*** VITTORIA! Hai raggiunto l'uscita! ***\n";
                cout << "Mosse effettuate: " << mosse << "\n";
                cout << "Punteggio finale: " << max(0, punteggio) << "\n";
                gameOver = true;
                vittoria = true;
                continue;
            }

            // Muovi il nemico dopo ogni turno valido
            muoviNemico();
            aggiornaAdiacente();

            // Ri-controlla PV dopo il nemico
            if (pv <= 0) {
                stampaMappa();
                cout << "\n*** SCONFITTA! Il nemico ti ha ucciso. ***\n";
                cout << "Mosse effettuate: " << mosse << "\n";
                gameOver = true;
                vittoria = false;
            }
        }

        salvaClassifica(vittoria);
        mostraClassifica();

        cout << "\nVuoi giocare ancora? (s/n): ";
        char risp;
        cin >> risp;
        if (risp != 's' && risp != 'S')
            giocaAnco = false;
    }

    cout << "\nGrazie per aver giocato!\n";
    return 0;
}