console.log("Ground Station Loaded");

const WS_URL = "ws://192.168.1.184/ws";

// =========================
// DOM ELEMENTS
// =========================

const connectBtn = document.getElementById("connect");
const graphViewModeBtn = document.getElementById("graphViewMode");
const reconstructBtn = document.getElementById("reconstruct");

const linkInfo = document.getElementById("linkInfo");
const flightData = document.getElementById("flightData");
const attitudeIndicator = document.getElementById("attitudeIndicator");
const graphContainer = document.getElementById("graphContainer");
const csvFileInput = document.getElementById("csvFile");
const horizon = document.getElementById("horizon");
const pitchLadder = document.getElementById("pitchLadder");

function buildPitchLadder()
{
    for(let angle = -40; angle <= 40; angle += 10)
    {
        if(angle === 0) continue;

        const row = document.createElement("div");
        row.style.position = "absolute";
        row.style.left = "0";
        row.style.width = "100%";
        row.style.top = `${ 3.18*(1- angle*4)}px`;

        // Left line
        const leftLine = document.createElement("div");
        leftLine.style.position = "absolute";
        leftLine.style.right = "50%";
        leftLine.style.width = "80px";
        leftLine.style.height = "2px";
        leftLine.style.background = "white";
        leftLine.style.marginRight = "20px";

        // Right line
        const rightLine = document.createElement("div");
        rightLine.style.position = "absolute";
        rightLine.style.left = "50%";
        rightLine.style.width = "80px";
        rightLine.style.height = "2px";
        rightLine.style.background = "white";
        rightLine.style.marginLeft = "20px";

         //Labels
        const leftLabel = document.createElement("div");
        leftLabel.innerText = Math.abs(angle-30);
        leftLabel.style.position = "absolute";
        leftLabel.style.right = "calc(50% + 120px)";
        leftLabel.style.top = "-10px";
        leftLabel.style.color = "white";

        const rightLabel = document.createElement("div");
        rightLabel.innerText = Math.abs(angle-30);
        rightLabel.style.position = "absolute";
        rightLabel.style.left = "calc(50% + 120px)";
        rightLabel.style.top = "-10px";
        rightLabel.style.color = "white";

        row.appendChild(leftLine);
        row.appendChild(rightLine);
        row.appendChild(leftLabel);
        row.appendChild(rightLabel);

        pitchLadder.appendChild(row);
    }
}

buildPitchLadder();
// =========================
// GLOBALS
// =========================

let socket = null;

let pitchData = [];
let rollData = [];
let yawData = [];

let timeData = [];

let startTime = Date.now();

let replayData = [];
let replayIndex = 0;
let replayTimer = null;

// =========================
// GRAPH
// =========================

Plotly.newPlot(
    graphContainer,
    [
        {
            x: [],
            y: [],
            name: "Pitch",
            mode: "lines"
        },
        {
            x: [],
            y: [],
            name: "Roll",
            mode: "lines"
        },
        /*{
            x: [],
            y: [],
            name: "Yaw",
            mode: "lines"
        }*/
    ],
    {
        title: "Aircraft Telemetry",
        xaxis: {
            title: "Time (s)"
        },
        yaxis: {
            title: "Degrees"
        }
    }
);

// =========================
// CONNECT
// =========================

function connectAircraft()
{
    if (socket)
    {
        socket.close();
    }

    linkInfo.innerHTML = "CONNECTING...";

    socket = new WebSocket(WS_URL);

    socket.onopen = () =>
    {
        console.log("Connected");
        linkInfo.innerHTML = "CONNECTED";
    };

    socket.onclose = () =>
    {
        console.log("Disconnected");
        linkInfo.innerHTML = "DISCONNECTED";
    };

    socket.onerror = () =>
    {
        console.log("WebSocket Error");
        linkInfo.innerHTML = "ERROR";
    };

    socket.onmessage = (event) =>
    {
        try
        {
            const data = JSON.parse(event.data);

            updateTelemetry(data);
        }
        catch(err)
        {
            console.error(err);
        }
    };
}

// =========================
// TELEMETRY
// =========================

function updateTelemetry(data)
{
    const pitch = data.pitch ?? 0;
    const roll = data.roll ?? 0;
    const yaw = data.yaw ?? 0;

    const t = (Date.now() - startTime) / 1000.0;

    pitchData.push(pitch);
    rollData.push(roll);
    yawData.push(yaw);

    timeData.push(t);

    if(timeData.length > 500)
    {
        timeData.shift();
        pitchData.shift();
        rollData.shift();
        yawData.shift();
    }

    flightData.innerHTML =
    `
    <h3>Live Telemetry</h3>

    Pitch: ${pitch.toFixed(2)}°<br>
    Roll: ${roll.toFixed(2)}°<br>
    Yaw: ${yaw.toFixed(2)}°
    `;

    updateArtificialHorizon(pitch, roll);

    Plotly.update(
        graphContainer,
        {
            x: [timeData, timeData, timeData],
            y: [pitchData, rollData, yawData]
        }
    );
}

// =========================
// ATTITUDE INDICATOR
// =========================



function updateArtificialHorizon(pitch, roll)
{
    const pitchScale = 8;

    horizon.style.transform =
        `translateY(${pitch * pitchScale}px)
         rotate(${-roll}deg)`;
}

// =========================
// CSV PARSER
// =========================

function parseCSV(csv)
{
    const lines = csv.trim().split("\n");

    if(lines.length < 2)
        return [];

    const headers = lines[0].split(",");

    const result = [];

    for(let i = 1; i < lines.length; i++)
    {
        const values = lines[i].split(",");

        const row = {};

        headers.forEach((header,index)=>
        {
            row[header.trim()] = values[index];
        });

        result.push(row);
    }

    return result;
}

// =========================
// REPLAY
// =========================

function reconstructFlight(csvText)
{
    replayData = parseCSV(csvText);

    if(replayData.length === 0)
    {
        alert("CSV empty");
        return;
    }

    pitchData = [];
    rollData = [];
    yawData = [];
    timeData = [];

    replayIndex = 0;

    if(replayTimer)
    {
        clearInterval(replayTimer);
    }

    replayTimer = setInterval(() =>
    {
        if(replayIndex >= replayData.length)
        {
            clearInterval(replayTimer);
            return;
        }

        const row = replayData[replayIndex];

        const pitch = parseFloat(row.pitch || 0);
        const roll = parseFloat(row.roll || 0);
        const yaw = parseFloat(row.yaw || 0);

        updateTelemetry({
            pitch,
            roll,
            yaw
        });

        replayIndex++;

    }, 100);
}

// =========================
// FILE LOADING
// =========================

csvFileInput.addEventListener("change",(event)=>
{
    const file = event.target.files[0];

    if(!file)
        return;

    const reader = new FileReader();

    reader.onload = (e)=>
    {
        reconstructFlight(e.target.result);
    };

    reader.readAsText(file);
});

// =========================
// BUTTONS
// =========================

connectBtn.addEventListener("click", connectAircraft);

graphViewModeBtn.addEventListener("click", () =>
{
    Plotly.relayout(graphContainer,
    {
        title: "Live Graphs"
    });
});

reconstructBtn.addEventListener("click", () =>
{
    csvFileInput.click();
});