import pandas as pd
import matplotlib.pyplot as plt


CSV_FILE = "log.csv"


def _load_data():
    """
    Load CSV and convert timestamps.
    """
    df = pd.read_csv(CSV_FILE)

    df["timestamp"] = pd.to_datetime(df["timestamp"])

    # Time elapsed since first sample
    df["seconds"] = (
        df["timestamp"] - df["timestamp"].iloc[0]
    ).dt.total_seconds()

    return df


def plotPitch(time=None):
    """
    Plot pitch vs time.

    Parameters
    ----------
    time : float or None
        Number of recent seconds to display.
        None = plot entire file.
    """

    df = _load_data()

    if time is not None:
        latest = df["seconds"].max()
        df = df[df["seconds"] >= latest - time]

    plt.figure(figsize=(10, 5))
    plt.plot(df["seconds"], df["pitch"])

    plt.title("Pitch vs Time")
    plt.xlabel("Time (s)")
    plt.ylabel("Pitch (degrees)")
    plt.grid(True)

    plt.tight_layout()
    plt.show()


def plotRoll(time=None):
    """
    Plot roll vs time.

    Parameters
    ----------
    time : float or None
        Number of recent seconds to display.
        None = plot entire file.
    """

    df = _load_data()

    if time is not None:
        latest = df["seconds"].max()
        df = df[df["seconds"] >= latest - time]

    plt.figure(figsize=(10, 5))
    plt.plot(df["seconds"], df["roll"])

    plt.title("Roll vs Time")
    plt.xlabel("Time (s)")
    plt.ylabel("Roll (degrees)")
    plt.grid(True)

    plt.tight_layout()
    plt.show()


if __name__ == "__main__":
    plotPitch()      # Entire file
    plotRoll()       # Entire file

    # Examples:
    # plotPitch(30)   # Last 30 seconds
    # plotRoll(60)    # Last 60 seconds