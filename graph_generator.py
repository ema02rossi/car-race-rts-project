import matplotlib.pyplot as plt

def plot_graph(y_values):
    """
    Genera un grafico con 30 punti sull'asse X (da 1 a 30) e i valori specificati sull'asse Y.

    :param y_values: Lista di 30 valori da rappresentare sull'asse Y.
    """
    if len(y_values) != 30:
        raise ValueError("Il vettore deve contenere esattamente 30 valori.")

    # Generazione dell'asse X (numeri da 1 a 30)
    x_values = list(range(1, 31))

    # Creazione del grafico
    plt.figure(figsize=(10, 6))
    plt.plot(x_values, y_values, '-o', color='blue', linewidth=2, markersize=6)
    plt.title("Physical_task (percentage of deadline miss)", fontsize=16)
    plt.xlabel("Period (ms)", fontsize=12)
    plt.ylabel("Percentage of deadline miss", fontsize=12)
    plt.grid(True, linestyle='--', alpha=0.7)
    plt.xticks(x_values, fontsize=10)
    plt.yticks(fontsize=10)
    plt.tight_layout()
    plt.show()

# Esempio di utilizzo
if __name__ == "__main__":
    # Vettore di 30 valori specificati
    y_values = [
        6.5, 0.67, 0, 0, 0, 0, 0, 0, 0, 0, 
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0
    ]

    # Genera il grafico
    plot_graph(y_values)