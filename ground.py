import asyncio
import websockets
import json
import csv
from datetime import datetime
from graph import plotPitch, plotRoll

data = dict()

def createFile():
    with open("log.csv", "w", newline="") as file:
        writer = csv.DictWriter(file,fieldnames=["timestamp", "pitch", "roll", "yaw", "magX", "magY", "magZ"])
        writer.writeheader()

async def connect_to_server():
    global data
    uri = "ws://192.168.1.184/ws"

    async with websockets.connect(uri) as websocket:

        while True:
            message = await websocket.recv()

            data = json.loads(message)

            print(
                f"Pitch: {data['pitch']:.2f} "
                f"Roll: {data['roll']:.2f} "
                f"Yaw: {data['yaw']:.2f}"
                f"MagX{data['magX']:.2f}: "
                f"MagY{data['magY']:.2f}: "
                f"MagZ{data['magZ']:.2f}: "
            )
            with open("log.csv", "a", newline="") as file:
                writer = csv.DictWriter(file,fieldnames=["timestamp", "pitch", "roll", "yaw","magX", "magY", "magZ"])

                row = {"timestamp": datetime.now().isoformat(),**data}

                writer.writerow(row)

            
createFile() 
asyncio.run(connect_to_server())



