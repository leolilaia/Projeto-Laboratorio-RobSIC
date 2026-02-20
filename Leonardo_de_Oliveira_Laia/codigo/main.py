import os
import glob
import pandas as pd
import numpy as np
import matplotlib.pyplot as plt
from scipy.signal import find_peaks, savgol_filter

def extrair_pontos(tempo, corrente):
    """
    Identifica os 6 pontos característicos usando filtro e derivadas.
    """
    # 1. Suavização para lidar com o ruído
    corrente_suav = savgol_filter(corrente, window_length=151, polyorder=3)
    derivada = savgol_filter(np.gradient(corrente_suav), window_length=151, polyorder=3)
    
    # 2. Determinar região de pulso (Onde a corrente é > 10% do máximo)
    limiar_ativo = np.max(corrente_suav) * 0.10
    regiao_ativa = np.where(corrente_suav > limiar_ativo)[0]
    
    if len(regiao_ativa) == 0:
        return None, None
        
    inicio_pulso = regiao_ativa[0]
    fim_pulso = regiao_ativa[-1]
    
    # F1: Início da subida (onde a derivada passa de 5% da taxa máxima de subida)
    limiar_deriv_pos = np.max(derivada) * 0.05
    f1_idx = np.where(derivada > limiar_deriv_pos)[0][0]
    
    # F6: Retorno ao nível basal (onde estabiliza após a descida)
    f6_candidatos = np.where((corrente_suav < limiar_ativo) & (np.arange(len(corrente_suav)) > fim_pulso))[0]
    f6_idx = f6_candidatos[0] if len(f6_candidatos) > 0 else len(corrente_suav) - 1
    
    # Encontrar Picos e Vales gerais na região ativa
    picos_idx, _ = find_peaks(corrente_suav[f1_idx:f6_idx], distance=50)
    picos_idx += f1_idx
    vales_idx, _ = find_peaks(-corrente_suav[f1_idx:f6_idx], distance=50)
    vales_idx += f1_idx
    
    # F2: Pico Intermediário / F4: Pico Máximo
    if len(picos_idx) >= 1:
        f2_idx = picos_idx[0]
        f4_idx = picos_idx[np.argmax(corrente_suav[picos_idx])]
        
        # F3: Vale Intermediário (entre F2 e F4)
        vales_entre = vales_idx[(vales_idx > f2_idx) & (vales_idx < f4_idx)]
        if len(vales_entre) > 0:
            f3_idx = vales_entre[np.argmin(corrente_suav[vales_entre])]
        else:
            f3_idx = f2_idx + np.argmin(corrente_suav[f2_idx:f4_idx]) if f4_idx > f2_idx else f2_idx + 10
    else:
        # Posições seguras caso o formato da onda fuja muito do padrão
        f2_idx, f3_idx, f4_idx = f1_idx + 100, f1_idx + 200, np.argmax(corrente_suav)
        
    # F5: Último ponto antes da descida
    limiar_deriv_neg = np.min(derivada) * 0.10
    descida_idx = np.where((derivada < limiar_deriv_neg) & (np.arange(len(derivada)) > f4_idx))[0]
    
    if len(descida_idx) > 0:
        f5_idx = descida_idx[0] - 10 
    else:
        f5_idx = f6_idx - 50
        
    indices = [f1_idx, f2_idx, f3_idx, f4_idx, f5_idx, f6_idx]
    return indices, corrente_suav

def main():
    # Estruturar pastas de saída automaticamente
    os.makedirs('../graficos/sinais_individuais', exist_ok=True)
    os.makedirs('../graficos/dispersao', exist_ok=True)
    
    # Carregar todos os 10 arquivos CSV
    caminhos_csv = glob.glob('../dados/*.csv')
    if not caminhos_csv:
        print("Nenhum CSV encontrado. Verifique se estão na pasta '../dados/'")
        return

    features_nomes = ['F1', 'F2', 'F3', 'F4', 'F5', 'F6']
    todas_features = {nome: [] for nome in features_nomes} # Guardará os dados para estatística
    
    for arquivo in caminhos_csv:
        nome_arquivo = os.path.basename(arquivo)
        print(f"Processando: {nome_arquivo}")
        
        # O edital diz que os CSVs possuem as mesmas características
        df = pd.read_csv(arquivo, skiprows=2, header=None)
        
        tempo = pd.to_numeric(df[0], errors='coerce')
        corrente = pd.to_numeric(df[1], errors='coerce')
        
        mask = tempo.notna() & corrente.notna()
        tempo = tempo[mask].values
        corrente = corrente[mask].values
        
        indices, corrente_suav = extrair_pontos(tempo, corrente)
        
        if not indices: continue
        
        # --- 4.1 Gráficos Individuais ---
        fig, ax = plt.subplots(figsize=(10, 6))
        ax.plot(tempo, corrente, color='lightgray', label='Sinal Original')
        ax.plot(tempo, corrente_suav, color='red', alpha=0.7, label='Sinal Suavizado')
        
        cores_pontos = ['blue', 'orange', 'green', 'magenta', 'cyan', 'brown']
        for i, idx in enumerate(indices):
            # Guardando o valor de Y (Corrente) para cálculo estatístico
            todas_features[features_nomes[i]].append(corrente_suav[idx])
            
            # Plot individual
            ax.plot(tempo[idx], corrente_suav[idx], marker='o', color=cores_pontos[i], 
                    markersize=8, label=features_nomes[i])
            
            # Plot dispersão geral
            plt.scatter(features_nomes[i], corrente_suav[idx], color=cores_pontos[i], alpha=0.6)
            
        ax.set_title(f"Extração de Pontos - {nome_arquivo}")
        ax.set_xlabel("Tempo (ms)")
        ax.set_ylabel("Corrente (A)")
        ax.legend()
        ax.grid(True)
        
        # Salvar o gráfico individual
        caminho_salvar = f"../graficos/sinais_individuais/plot_{nome_arquivo.replace('.csv', '.png')}"
        fig.savefig(caminho_salvar)
        plt.close(fig) # Fecha o gráfico para não pesar a memória
        
   # --- 4.2 Gráfico de Dispersão Geral ---
    # Criamos a tela depois que todos os dados foram coletados
    plt.figure(figsize=(10, 6))
    cores_pontos = ['blue', 'orange', 'green', 'magenta', 'cyan', 'brown']
    
    # Pega os dados guardados na nossa tabela estatística e plota
    for i, f_nome in enumerate(features_nomes):
        valores_y = todas_features[f_nome]
        valores_x = [f_nome] * len(valores_y) 
        plt.scatter(valores_x, valores_y, color=cores_pontos[i], alpha=0.7, s=100, label=f_nome)

    plt.title("Dispersão Geral das Features Extraídas (Amplitudes)")
    plt.xlabel("Features")
    plt.ylabel("Corrente (A)")
    plt.legend()
    plt.grid(True, linestyle='--', alpha=0.7)
    
    # Salvar o gráfico
    plt.savefig("../graficos/dispersao/dispersao_geral.png")
    plt.close()
    
    # --- 4.3 Tabela Estatística ---
    print("\n" + "="*40)
    print(f"{'Feature':<10} | {'Média (A)':<10} | {'Desvio Padrão':<10}")
    print("="*40)
    for f in features_nomes:
        valores = todas_features[f]
        if valores:
            media = np.mean(valores)
            desvio = np.std(valores)
            print(f"{f:<10} | {media:<10.4f} | {desvio:<10.4f}")
    print("="*40)

if __name__ == "__main__":
    main()