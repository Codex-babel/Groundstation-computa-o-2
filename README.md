# 🛰️ Ground Station - Estação de Solo

Software de interface gráfica e monitoramento de telemetria em tempo real para o projeto de Foguetagem/Aerespacial, desenvolvido em **Python** utilizando **PyQt5** e **PyQtGraph**.

---

## 🚀 Funcionalidades

* **Monitoramento em Tempo Real:** Gráficos dinâmicos de alta performance atualizados a ~30 FPS usando `pyqtgraph`.
* **Dashboard Configurável:** Layout em quadrantes dinâmicos onde o operador pode escolher qual sensor monitorar em tempo real através de arquivos de configuração (`config.json`).
* **Comunicação Serial Robusta:** Leitura de dados em segundo plano via `threading` para evitar travamentos na interface, com cálculo automático de taxa de transmissão (BPS).
* **Envio de Comandos:** Painel de controle para envio de comandos de rádio, ajuste de frequência e controle de início/parada de telemetria.
* **Logging Automático:** Salvamento contínuo dos pacotes de telemetria em arquivos `.csv` com marcação de tempo de alta precisão.

---

## 🛠️ Tecnologias e Bibliotecas Utilizadas

O projeto faz uso das seguintes bibliotecas e módulos:

* **[Python 3.x](https://www.python.org/)** — Linguagem principal de desenvolvimento.
* **[PyQt5](https://riverbankcomputing.com/software/pyqt5/intro)** — Framework de interface gráfica (GUI), gerenciamento de janelas, layouts e temporizadores (`QTimer`).
* **[PyQtGraph](https://www.pyqtgraph.org/)** — Biblioteca gráfica otimizada para plotagem de curvas de telemetria em tempo real.
* **[PySerial](https://pythonhosted.org/pyserial/)** — Comunicação serial assíncrona para leitura e escrita na porta COM.
* **Módulos Nativos (`struct`, `json`, `threading`, `csv`, `datetime`, `os`)** — Tratamento de pacotes binários, parsing de protocolo, salvamento de logs e recarregamento dinâmico de configurações.

---

## 📂 Estrutura do Projeto

```text
├── Comunication/
│   └── ProtocolParser.py   # Validação de cabeçalhos e decodificação de pacotes binários
├── Data/
│   └── CSVLogger.py        # Buffer e gravação de logs de telemetria em CSV
├── Managers/
│   ├── CommandManager.py   # Envio de comandos estruturados via serial
│   ├── DashboardManager.py # Gerenciamento dos gráficos e quadrantes
│   └── SerialManager.py    # Controle da conexão serial em background
├── main.py                 # Ponto de entrada da aplicação (Janela Principal)
├── config.json             # Configurações de sensores, baudrate e protocolo
└── requirements.txt        # Dependências do projeto
