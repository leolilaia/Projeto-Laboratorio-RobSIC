#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <cmath>
#include <numeric>
#include <iomanip>
#include <dirent.h> // Biblioteca universal para ler pastas (compatível com MinGW/Windows)

using namespace std;

// Classe responsável por armazenar e processar cada sinal individualmente
class SignalProcessor {
private:
    string filename;
    vector<double> tempo;
    vector<double> corrente;
    vector<double> corrente_suavizada;
    
    int f1_idx, f2_idx, f3_idx, f4_idx, f5_idx, f6_idx;

    // Média Móvel para suavizar o ruído do sinal
    void aplicarFiltroMediaMovel(int window_size) {
        corrente_suavizada.assign(corrente.size(), 0.0);
        int half_window = window_size / 2;
        
        for (size_t i = 0; i < corrente.size(); ++i) {
            double sum = 0.0;
            int count = 0;
            for (int j = -half_window; j <= half_window; ++j) {
                if (i + j >= 0 && i + j < corrente.size()) {
                    sum += corrente[i + j];
                    count++;
                }
            }
            corrente_suavizada[i] = sum / count;
        }
    }

    // Lógica matemática para achar os 6 pontos
    void extrairFeatures() {
        if (corrente_suavizada.empty()) return;

        double max_curr = 0;
        for (double val : corrente_suavizada) {
            if (val > max_curr) max_curr = val;
        }

        double limiar_ativo = max_curr * 0.10;
        int inicio_pulso = -1, fim_pulso = -1;

        // 1. Encontrar o pulso principal
        for (size_t i = 0; i < corrente_suavizada.size(); ++i) {
            if (corrente_suavizada[i] > limiar_ativo) {
                if (inicio_pulso == -1) inicio_pulso = i;
                fim_pulso = i;
            }
        }
        if (inicio_pulso == -1) return;

        // 2. Derivada Discreta
        vector<double> derivada(corrente_suavizada.size(), 0.0);
        double max_deriv = 0, min_deriv = 0;
        for (size_t i = 1; i < corrente_suavizada.size() - 1; ++i) {
            derivada[i] = (corrente_suavizada[i+1] - corrente_suavizada[i-1]) / 2.0;
            if (derivada[i] > max_deriv) max_deriv = derivada[i];
            if (derivada[i] < min_deriv) min_deriv = derivada[i];
        }

        // F1: Início da subida
        double limiar_deriv_pos = max_deriv * 0.05;
        f1_idx = inicio_pulso; 
        for (size_t i = 0; i <= inicio_pulso + 100 && i < derivada.size(); ++i) {
            if (derivada[i] > limiar_deriv_pos) {
                f1_idx = i;
                break;
            }
        }

        // F6: Retorno ao basal
        f6_idx = corrente_suavizada.size() - 1;
        for (size_t i = fim_pulso; i < corrente_suavizada.size(); ++i) {
            if (corrente_suavizada[i] < limiar_ativo) {
                f6_idx = i;
                break;
            }
        }

        // 3. Picos e Vales
        vector<int> picos;
        vector<int> vales;
        for (int i = f1_idx + 1; i < f6_idx - 1; ++i) {
            if (corrente_suavizada[i] > corrente_suavizada[i-1] && corrente_suavizada[i] > corrente_suavizada[i+1]) {
                picos.push_back(i);
            }
            if (corrente_suavizada[i] < corrente_suavizada[i-1] && corrente_suavizada[i] < corrente_suavizada[i+1]) {
                vales.push_back(i);
            }
        }

        // F2, F3 e F4
        if (!picos.empty()) {
            f2_idx = picos.front();
            f4_idx = picos.front();
            double val_max = corrente_suavizada[f4_idx];
            for (int p : picos) {
                if (corrente_suavizada[p] > val_max) {
                    val_max = corrente_suavizada[p];
                    f4_idx = p; 
                }
            }
            
            f3_idx = f2_idx;
            double min_val = corrente_suavizada[f2_idx];
            for (int v : vales) {
                if (v > f2_idx && v < f4_idx) {
                    if (corrente_suavizada[v] < min_val) {
                        min_val = corrente_suavizada[v];
                        f3_idx = v;
                    }
                }
            }
        } else {
            f2_idx = f1_idx + 10;
            f3_idx = f1_idx + 20;
            f4_idx = f1_idx + 30;
        }

        // F5: Último ponto antes da descida
        double limiar_deriv_neg = min_deriv * 0.10;
        f5_idx = f6_idx - 50;
        for (int i = f4_idx; i < f6_idx; ++i) {
            if (derivada[i] < limiar_deriv_neg) {
                f5_idx = i - 10;
                break;
            }
        }
    }

public:
    SignalProcessor(const string& filepath, const string& name) {
        filename = name;
        
        ifstream file(filepath);
        if (!file.is_open()) {
            cerr << "Erro ao abrir o arquivo: " << filepath << endl;
            return;
        }

        string line;
        for (int i = 0; i < 3; ++i) {
            getline(file, line);
        }

        while (getline(file, line)) {
            stringstream ss(line);
            string val_tempo, val_corrente;
            
            if (getline(ss, val_tempo, ',') && getline(ss, val_corrente, ',')) {
                try {
                    tempo.push_back(stod(val_tempo));
                    corrente.push_back(stod(val_corrente));
                } catch (const invalid_argument& e) {
                    continue;
                }
            }
        }
        file.close();
    }

    void processar() {
        if (corrente.empty()) return;
        aplicarFiltroMediaMovel(151);
        extrairFeatures();
    }

    vector<double> getFeaturesValues() const {
        if (corrente_suavizada.empty()) return vector<double>(6, 0.0);
        return {
            corrente_suavizada[f1_idx], corrente_suavizada[f2_idx],
            corrente_suavizada[f3_idx], corrente_suavizada[f4_idx],
            corrente_suavizada[f5_idx], corrente_suavizada[f6_idx]
        };
    }
};

int main() {
    string diretorio_dados = "../dados/";
    DIR *dir;
    struct dirent *ent;

    cout << "Iniciando processamento em C++ (OOP)..." << endl;
    
    vector<vector<double>> todas_features(6);

    // Abre o diretório usando dirent.h
    if ((dir = opendir(diretorio_dados.c_str())) != NULL) {
        while ((ent = readdir(dir)) != NULL) {
            string file_name = ent->d_name;
            
            // Verifica se é um arquivo CSV
            if (file_name.find(".csv") != string::npos) {
                string filepath = diretorio_dados + file_name;
                
                SignalProcessor sinal(filepath, file_name);
                sinal.processar();
                
                vector<double> vals = sinal.getFeaturesValues();
                for (int i = 0; i < 6; ++i) {
                    todas_features[i].push_back(vals[i]);
                }
            }
        }
        closedir(dir);
    } else {
        cerr << "Erro: Pasta '../dados/' nao encontrada!" << endl;
        return 1;
    }

    // Tabela Estatística
    cout << "\n========================================" << endl;
    cout << left << setw(10) << "Feature" << " | " << setw(10) << "Media (A)" << " | " << "Desvio Padrao" << endl;
    cout << "========================================" << endl;
    
    for (int i = 0; i < 6; ++i) {
        if (todas_features[i].empty()) continue;
        
        double soma = accumulate(todas_features[i].begin(), todas_features[i].end(), 0.0);
        double media = soma / todas_features[i].size();
        
        double soma_quadrados = 0;
        for (double val : todas_features[i]) {
            soma_quadrados += (val - media) * (val - media);
        }
        double desvio_padrao = sqrt(soma_quadrados / todas_features[i].size());

        cout << "F" << (i + 1) << "         | " 
             << fixed << setprecision(4) << setw(10) << media << " | " 
             << desvio_padrao << endl;
    }
    cout << "========================================" << endl;

    return 0;
}