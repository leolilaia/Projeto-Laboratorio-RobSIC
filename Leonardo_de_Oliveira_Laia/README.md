# Desafio Técnico: Extração de Pontos Característicos em Sinais (FAPEMIG)

Este projeto contém a solução estruturada para o processamento e análise de sinais temporais. O objetivo central é identificar automaticamente 6 pontos característicos (features) em formas de onda e gerar a respectiva análise estatística dos dados.

**Diferencial da Entrega:**
Pensando no perfil de pesquisa do laboratório RobSIC e na aplicação em ambientes simulados e sistemas embarcados, este desafio foi abordado e solucionado utilizando **duas linguagens distintas**, demonstrando flexibilidade e foco em diferentes requisitos do projeto:
1. **Python:** Abordagem focada em prototipagem rápida, visualização gráfica de alta qualidade e aplicação de filtros avançados baseados em processamento de sinais (Savitzky-Golay).
2. **C++ (Orientado a Objetos):** Abordagem focada em performance, controle de memória e implementação nativa de filtros de Média Móvel e Derivada Discreta, características fundamentais para o processamento de sinais em sistemas com recursos computacionais limitados (embarcados).

## Estrutura do Projeto

O repositório foi organizado da seguinte forma para facilitar a avaliação:

- `/codigo/`: Diretório contendo os códigos-fonte desenvolvidos (`main.py` e `main.cpp`).
- `/dados/`: Diretório contendo os 10 arquivos CSV originais fornecidos como entrada.
- `/graficos/`: Diretório destinado às saídas visuais:
  - `/sinais_individuais/`: Gráficos gerados para cada forma de onda com as 6 features destacadas.
  - `/dispersao/`: Gráfico de dispersão geral contendo todas as features extraídas.
- `README.md`: Este documento de instrução e apresentação.

---

## Solução 1: Python

### Bibliotecas Utilizadas
- **`pandas`**: Para leitura ágil e estruturação dos dados dos arquivos CSV.
- **`numpy`**: Para operações matemáticas em arrays e cálculos estatísticos (Média e Desvio Padrão).
- **`matplotlib`**: Para a plotagem dos sinais e geração dos arquivos de imagem `.png`.
- **`scipy`**: Utilizada especificamente para a aplicação do filtro Savitzky-Golay (`scipy.signal.savgol_filter`), visando a remoção de ruídos sem distorcer as características do sinal, e para a localização de extremos locais (`scipy.signal.find_peaks`).

### Instruções de Execução (Python)
1. Certifique-se de possuir o Python 3 instalado.
2. Instale as dependências executando o comando no terminal:

        pip install pandas numpy matplotlib scipy

3. Navegue até o diretório do código fonte:

        cd codigo

4. Execute o script principal:

        python main.py

*(A execução gerará os gráficos nas pastas correspondentes e imprimirá a tabela estatística no console).*

---

## Solução 2: C++ 

A solução em C++ foi modelada utilizando Orientação a Objetos. A classe `SignalProcessor` encapsula todo o pipeline: leitura, suavização (Média Móvel) e extração matemática dos pontos via Derivada Discreta. Para a leitura em lote dos arquivos CSV, optou-se pela biblioteca `<dirent.h>`, garantindo total compatibilidade tanto em ambientes Windows (MinGW) quanto Linux.

### Instruções de Compilação e Execução (C++)
1. Navegue até o diretório do código fonte:

        cd codigo

2. Compile o código utilizando o `g++`:

        g++ main.cpp -o main

3. Execute o programa recém-compilado:
   - **No Windows:** `.\main` ou `.\main.exe`
   - **No Linux/Mac:** `./main`

*(O programa processará os arquivos e imprimirá a tabela estatística formatada diretamente no console).*