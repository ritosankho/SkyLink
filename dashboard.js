console.log("Ground Station Loaded");

const WS_URL = "ws://192.168.4.1/ws";

// =========================
// DOM ELEMENTS
// =========================

const connectBtn = document.getElementById("connect");
const toggleGraphsBtn = document.getElementById("toggleGraphsBtn"); // Updated ID
const reconstructBtn = document.getElementById("reconstruct");

const linkInfo = document.getElementById("linkInfo");
const flightData = document.getElementById("flightData");
const attitudeIndicator = document.getElementById("attitudeIndicator");
const visualizationsContainer = document.getElementById("visualizationsContainer"); // New container
const csvFileInput = document.getElementById("csvFile");
const horizon = document.getElementById("horizon");
const pitchLadder = document.getElementById("pitchLadder");
const loggingBtn = document.getElementById("logButton");

//let link = ""

// Logging Globals
let isLogging = false;
let logBuffer = [];

function buildPitchLadder() {
    for (let angle = -40; angle <= 40; angle += 10) {
        if (angle === 0) continue;

        const row = document.createElement("div");
        row.style.position = "absolute";
        row.style.left = "0";
        row.style.width = "100%";
        row.style.top = `${3.18 * (1 - angle * 4)}px`;

        const leftLine = document.createElement("div");
        leftLine.style.position = "absolute";
        leftLine.style.right = "50%";
        leftLine.style.width = "80px";
        leftLine.style.height = "2px";
        leftLine.style.background = "white";
        leftLine.style.marginRight = "20px";

        const rightLine = document.createElement("div");
        rightLine.style.position = "absolute";
        rightLine.style.left = "50%";
        rightLine.style.width = "80px";
        rightLine.style.height = "2px";
        rightLine.style.background = "white";
        rightLine.style.marginLeft = "20px";

        const leftLabel = document.createElement("div");
        leftLabel.innerText = Math.abs(angle - 30);
        leftLabel.style.position = "absolute";
        leftLabel.style.right = "calc(50% + 120px)";
        leftLabel.style.top = "-10px";
        leftLabel.style.color = "white";

        const rightLabel = document.createElement("div");
        rightLabel.innerText = Math.abs(angle - 30);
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
let altData = [];
let timeData = [];
let headingData = [];

// 3D Path Globals
let posX = [0];
let posY = [0];
let posZ = [0];
let heading = 0;

let startTime = Date.now();
let replayData = [];
let replayIndex = 0;
let replayTimer = null;

// =========================
// GRAPHS INITIALIZATION
// =========================

const commonLayout = { margin: { t: 40, l: 40, r: 20, b: 40 } };

// 1. Pitch Graph
Plotly.newPlot("pitchGraph", [{ x: [], y: [], type: "scattergl", mode: "lines", line: { color: 'blue' } }],
    { title: "Pitch", xaxis: { title: "Time (s)" }, yaxis: { title: "Degrees" }, ...commonLayout });

// 2. Roll Graph
Plotly.newPlot("rollGraph", [{ x: [], y: [], type: "scattergl", mode: "lines", line: { color: 'red' } }],
    { title: "Roll", xaxis: { title: "Time (s)" }, yaxis: { title: "Degrees" }, ...commonLayout });

// 3. Altitude Graph
Plotly.newPlot("altGraph", [{ x: [], y: [], type: "scattergl", mode: "lines", line: { color: 'green' } }],
    { title: "Altitude", xaxis: { title: "Time (s)" }, yaxis: { title: "Feet" }, ...commonLayout });
/// 4. 3D Flight Path Simulation
try {
    Plotly.newPlot("flightPath3D", [{
        x: [0], y: [0], z: [8500],
        type: "scatter3d",
        mode: "lines",
        line: { width: 5, color: 'purple' }
    }], {
        title: "3D Flight Path Simulation",
        scene: {
            xaxis: { title: "X Distance" },
            yaxis: { title: "Y Distance" },
            zaxis: { title: "Altitude (ft)", range: [8000, 9000] }
        },
        margin: { t: 40, l: 0, r: 0, b: 0 }
    });
} catch (error) {
    console.error("Failed to initialize 3D plot. WebGL might be blocked.", error);
    document.getElementById("flightPath3D").innerHTML = "<h3 style='color:red; text-align:center;'>3D Graph failed to load. Check WebGL permissions.</h3>";
}

// =========================
// CONNECT
// =========================

function connectAircraft() {
    if (socket) socket.close();
    linkInfo.innerHTML = "CONNECTING...";
    socket = new WebSocket(WS_URL);
    socket.binaryType = "arraybuffer";
    socket.onopen = () => {
        console.log("WebSocket connected");
        linkInfo.innerHTML = "Connected";
    };
    socket.onclose = () => { linkInfo.innerHTML = " <p style='color:red;'>Primary Link Status: DISCONNECTED<br><br>Secondary Link Status: DISCONNECTED</p>"; };
    socket.onerror = () => { linkInfo.innerHTML = "ERROR"; };
    socket.onmessage = (event) => {

        if (!(event.data instanceof ArrayBuffer))
            return;

        if (event.data.byteLength !== 13)
            return;

        try {
            const view = new DataView(event.data);

            const data = {
                p: view.getInt16(0, true),
                r: view.getInt16(2, true),
                h: view.getUint16(4, true),
                a: view.getInt16(6, true),
                g: view.getFloat32(8, true),
                l: view.getUint8(12)
            };

            console.log(data);

            updateTelemetry(data);

            if (data.l === 0) {
                linkInfo.innerHTML =
                    "<p>Primary Link Status: CONNECTED</p><p>Secondary Link Status: CONNECTED</p>";
            }
            else {
                linkInfo.innerHTML =
                    "<p style='color:red;'>Primary Link Status: DISCONNECTED</p><p>Secondary Link Status: CONNECTED</p>";
            }
        }
        catch (err) {
            console.error(err);
        }

    };
}

// =========================
// TELEMETRY
// =========================

function updateTelemetry(data) {
    const pitch = Math.round(data.p ?? 0);
    const roll = Math.round(data.r ?? 0);
    const alt = Math.round(data.a ?? 0);
    const aircraftHeading = Math.round(data.h ?? 27);
    //link = data.l;
    const t = (Date.now() - startTime) / 1000.0;

    flightData.innerHTML = `
    <h3>Live Telemetry</h3>
    Pitch: ${pitch.toFixed(2)}<br>
    Roll: ${roll.toFixed(2)}<br>
    Altitude: ${alt} ft<br>
    Heading: ${aircraftHeading.toString().padStart(3, "0")}<br>
    `;

    let gLoad = data.g ?? 1;
    if (Math.abs(roll) > 25) {
        flightData.innerHTML += `<p style="color: red;"><b>Bank Angle</b></p>`
    }
    if (gLoad > 3) {
        flightData.innerHTML += `<p style ="color: red;"><b>      Airframe Overload Detected.</b></p>`
        isLogging = true;
        loggingBtn.innerText = "Stop Logging & Save";
        loggingBtn.style.backgroundColor = "#ff4444";
        loggingBtn.style.color = "white";

    }


    // --- CSV LOGGING ---
    if (isLogging) {
        //  raw timestamp (ms) and data
        logBuffer.push(`${Date.now()},${pitch.toFixed(2)},${roll.toFixed(2)},${alt},${aircraftHeading}`);
    }

    pitchData.push(pitch);
    rollData.push(roll);
    altData.push(alt);
    timeData.push(t);
    headingData.push(aircraftHeading);



    const velocity = 150; // Arbitrary simulated velocity in ft/s
    //Gravity = 32.2; // ft/s^2

    heading = aircraftHeading;

    const lastX = posX[posX.length - 1] || 0;
    const lastY = posY[posY.length - 1] || 0;
    const dt = 100;

    posX.push(lastX + velocity * Math.sin(heading * (Math.PI / 180)) * dt);
    posY.push(lastY + velocity * Math.cos(heading * (Math.PI / 180)) * dt);
    posZ.push(alt);

    // Sliding Window
    if (timeData.length > 500) {
        timeData.shift(); pitchData.shift(); rollData.shift(); altData.shift();
        posX.shift(); posY.shift(); posZ.shift(); headingData.shift();
    }



    updateArtificialHorizon(pitch, roll);

    // Update Side-by-Side Graphs
    Plotly.update("pitchGraph", { x: [timeData], y: [pitchData] });
    Plotly.update("rollGraph", { x: [timeData], y: [rollData] });
    Plotly.update("altGraph", { x: [timeData], y: [altData] });

    // Update 3D Path
    Plotly.update("flightPath3D", { x: [posX], y: [posY], z: [posZ] });
}

// =========================
// ATTITUDE INDICATOR
// =========================

function updateArtificialHorizon(pitch, roll) {
    const pitchScale = 8;
    horizon.style.transform = `translateY(${pitch * pitchScale}px) rotate(${-roll}deg)`;
}

// =========================
// CSV PARSER
// =========================

function parseCSV(csv) {
    const lines = csv.trim().split("\n");
    if (lines.length < 2) return [];
    const headers = lines[0].split(",");
    const result = [];
    for (let i = 1; i < lines.length; i++) {
        const values = lines[i].split(",");
        const row = {};
        headers.forEach((header, index) => { row[header.trim()] = values[index]; });
        result.push(row);
    }
    return result;
}

// =========================
// REPLAY
// =========================

function reconstructFlight(csvText) {
    replayData = parseCSV(csvText);
    if (replayData.length === 0) { alert("CSV empty"); return; }

    pitchData = []; rollData = []; altData = []; timeData = [];
    posX = [0]; posY = [0]; posZ = [0]; heading = 0;
    replayIndex = 0;

    if (replayTimer) clearInterval(replayTimer);

    replayTimer = setInterval(() => {
        if (replayIndex >= replayData.length) {
            clearInterval(replayTimer);
            return;
        }

        const row = replayData[replayIndex];
        updateTelemetry({
            p: parseFloat(row.pitch || 0),
            r: parseFloat(row.roll || 0),
            a: parseFloat(row.altitude || 0),
            h: parseFloat(row.heading || 27),
            g: 1,
            l: 0
        });

        replayIndex++;
    }, 100);
}

// =========================
// FILE LOADING
// =========================

csvFileInput.addEventListener("change", (event) => {
    const file = event.target.files[0];
    if (!file) return;
    const reader = new FileReader();
    reader.onload = (e) => { reconstructFlight(e.target.result); };
    reader.readAsText(file);
});

// =========================
// BUTTONS
// =========================

connectBtn.addEventListener("click", connectAircraft);

// Toggle all Visualizations
toggleGraphsBtn.addEventListener("click", () => {
    if (visualizationsContainer.style.display === "none") {
        visualizationsContainer.style.display = "block";
    } else {
        visualizationsContainer.style.display = "none";
    }
});

reconstructBtn.addEventListener("click", () => {
    csvFileInput.click();
});

// =========================
// CSV LOGGER
// =========================

loggingBtn.addEventListener("click", () => {
    if (!isLogging) {
        // START LOGGING
        isLogging = true;

        // Initialize the buffer with the CSV headers
        logBuffer = ["timestamp,pitch,roll,altitude,heading"];

        // Visual indicator that recording is live
        loggingBtn.innerText = "Stop Logging & Save";
        loggingBtn.style.backgroundColor = "#ff4444";
        loggingBtn.style.color = "white";

        console.log("Telemetry logging started...");
    } else {
        // STOP LOGGING & EXPORT
        isLogging = false;

        // Reset button visuals
        loggingBtn.innerText = "Start Logging";
        loggingBtn.style.backgroundColor = "";
        loggingBtn.style.color = "";

        console.log("Telemetry logging stopped. Compiling file...");
        exportCSV();
    }
});

function exportCSV() {
    // Prevent exporting an empty file if they clicked start/stop instantly
    if (logBuffer.length <= 1) {
        console.warn("No data logged.");
        return;
    }

    // Join the array into a single string with newline characters
    const csvContent = logBuffer.join("\n");

    // Create a Blob containing the CSV data
    const blob = new Blob([csvContent], { type: "text/csv;charset=utf-8;" });

    // Generate a temporary URL for the Blob
    const url = URL.createObjectURL(blob);

    // Create an invisible anchor tag to force the download
    const link = document.createElement("a");
    link.setAttribute("href", url);

    // Name the file with a clean timestamp
    const dateStr = new Date().toISOString().replace(/[:.]/g, "-");
    link.setAttribute("download", `flight_log_${dateStr}.csv`);

    // Trigger the download and clean up the DOM
    document.body.appendChild(link);
    link.click();
    document.body.removeChild(link);

    // Free up browser memory
    URL.revokeObjectURL(url);
    logBuffer = [];
}