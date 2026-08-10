#ifndef WEBPAGE_H
#define WEBPAGE_H

const char WEBPAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>

<head>

<meta charset="UTF-8">

<meta name="viewport"
      content="width=device-width,initial-scale=1">

<title>ROBOT RX-7 Controller</title>

<style>

/* =====================================================
   GLOBAL
   ===================================================== */

* {
    box-sizing: border-box;
}

body {
    margin: 0;
    padding: 20px;

    background-color: #f4f7f9;
    color: #334155;

    font-family:
        -apple-system,
        BlinkMacSystemFont,
        "Segoe UI",
        Roboto,
        Helvetica,
        Arial,
        sans-serif;

    min-height: 100vh;
    overflow-x: hidden;
}


/* =====================================================
   HEADER
   ===================================================== */

.header {

    display: flex;

    justify-content: space-between;
    align-items: center;

    margin-bottom: 10px;

    padding: 10px 15px;

    background: transparent;

    font-size: 14px;

    color: #64748b;

    font-weight: 500;
}


.status-indicator {

    display: flex;

    align-items: center;

    gap: 8px;
}


.status-dot {

    width: 8px;
    height: 8px;

    border-radius: 50%;

    background: #f59e0b;
}


.header-icons {

    display: flex;

    align-items: center;

    gap: 15px;
}


/* =====================================================
   BATTERY HEADER
   PIN AO - KHONG DOC ADC
   ===================================================== */

.battery-header {

    color: #16a34a;

    font-weight: 700;
}


/* =====================================================
   TITLE
   ===================================================== */

.title {

    text-align: center;

    font-size: 28px;

    font-weight: 600;

    margin: 10px 0 30px;

    color: #1e293b;

    letter-spacing: 1px;
}


/* =====================================================
   MAIN CONTROLLER
   ===================================================== */

.controller {

    display: grid;

    grid-template-columns:
        1fr
        1.2fr
        1fr;

    gap: 20px;

    max-width: 1100px;

    margin: 0 auto;
}


/* =====================================================
   PANEL
   ===================================================== */

.panel {

    background: #ffffff;

    border-radius: 16px;

    padding: 25px;

    box-shadow:
        0 4px 6px -1px rgba(0,0,0,0.05),
        0 2px 4px -1px rgba(0,0,0,0.03);

    border: 1px solid #e2e8f0;

    display: flex;

    flex-direction: column;

    justify-content: center;

    align-items: center;
}


/* =====================================================
   D-PAD
   ===================================================== */

.dpad {

    display: grid;

    grid-template-columns:
        1fr 1fr 1fr;

    grid-template-rows:
        1fr 1fr 1fr;

    gap: 10px;

    margin-bottom: 25px;
}


.dpad-btn {

    width: 70px;
    height: 60px;

    border: none;

    background: #bae6fd;

    color: #0369a1;

    border-radius: 8px;

    font-size: 12px;

    font-weight: 600;

    cursor: pointer;

    transition:
        background-color 0.2s,
        transform 0.1s;
}


.dpad-btn:hover {

    background: #7dd3fc;
}


.dpad-btn:active {

    transform: scale(0.95);
}


.dpad-center {

    background: #e2e8f0;

    color: #475569;
}


.dpad-center:hover {

    background: #cbd5e1;
}


.dpad-empty {

    visibility: hidden;
}


/* =====================================================
   STAND / SIT
   ===================================================== */

.mode-select {

    display: flex;

    gap: 15px;
}


.mode-btn {

    padding: 10px 20px;

    background: #f1f5f9;

    border: 1px solid #cbd5e1;

    color: #475569;

    border-radius: 8px;

    cursor: pointer;

    font-size: 12px;

    font-weight: 600;

    transition: background 0.2s;
}


.mode-btn:hover {

    background: #e2e8f0;
}


/* =====================================================
   BATTERY PANEL
   ===================================================== */

.battery-panel {

    width: 100%;

    text-align: center;

    margin-bottom: 30px;
}


.battery-title {

    font-size: 24px;

    font-weight: 600;

    color: #16a34a;

    margin-bottom: 15px;
}


.battery-bar {

    width: 100%;

    height: 10px;

    background: #dcfce7;

    border-radius: 10px;

    overflow: hidden;

    margin-bottom: 15px;
}


.battery-fill {

    width: 100%;

    height: 100%;

    background:
        linear-gradient(
            90deg,
            #22c55e,
            #16a34a
        );

    border-radius: 10px;
}


.battery-info {

    color: #64748b;

    font-size: 13px;

    font-weight: 600;
}


.fake-label {

    margin-top: 5px;

    color: #94a3b8;

    font-size: 10px;

    letter-spacing: 1px;
}


/* =====================================================
   OBSTACLE SENSOR PANEL
   ===================================================== */

.sensor-panel {

    width: 100%;

    text-align: center;

    border-top: 1px solid #e2e8f0;

    padding-top: 20px;

    margin-bottom: 24px;
}


.sensor-title {

    color: #0f172a;

    font-size: 13px;

    font-weight: 800;

    letter-spacing: 1px;

    margin-bottom: 8px;
}


.sensor-reading {

    color: #0f766e;

    font-size: 22px;

    font-weight: 700;

    margin-bottom: 6px;
}


.sensor-action {

    color: #64748b;

    font-size: 11px;

    font-weight: 700;

    min-height: 16px;

    margin-bottom: 12px;
}


.sensor-safety-btn {

    width: 100%;

    padding: 11px;

    border: 0;

    border-radius: 10px;

    background: #ccfbf1;

    color: #0f766e;

    font-size: 12px;

    font-weight: 800;

    cursor: pointer;
}


.sensor-safety-btn.off {

    background: #fee2e2;

    color: #b91c1c;
}


/* =====================================================
   STOP BUTTON
   ===================================================== */

.stop-btn {

    width: 100%;

    padding: 20px;

    background: #fecdd3;

    color: #be123c;

    border: none;

    border-radius: 12px;

    font-size: 16px;

    font-weight: bold;

    cursor: pointer;

    letter-spacing: 1px;

    transition:
        background 0.2s,
        transform 0.1s;
}


.stop-btn:hover {

    background: #fda4af;
}


.stop-btn:active {

    transform: scale(0.98);
}


/* =====================================================
   ACTION BUTTONS
   ===================================================== */

.button-grid {

    display: grid;

    grid-template-columns:
        1fr 1fr;

    gap: 15px;

    width: 100%;
}


.action-btn {

    min-height: 75px;

    border: none;

    border-radius: 12px;

    font-size: 12px;

    font-weight: 600;

    cursor: pointer;

    transition:
        transform 0.1s,
        opacity 0.2s;
}


.action-btn:hover {

    opacity: 0.9;
}


.action-btn:active {

    transform: scale(0.95);
}


.btn-action {

    background: #bbf7d0;

    color: #166534;
}


.btn-system {

    background: #bfdbfe;

    color: #1e3a8a;
}


.btn-back {

    background: #fed7aa;

    color: #9a3412;
}


.btn-wave {

    background: #fef08a;

    color: #854d0e;
}


/* =====================================================
   CALIBRATE BUTTON
   ===================================================== */

.btn-calibrate {

    background: #ddd6fe;

    color: #5b21b6;

    grid-column: 1 / 3;
}


.btn-calibrate:hover {

    background: #c4b5fd;
}


/* =====================================================
   BOTTOM NAVIGATION
   ===================================================== */

.bottom-nav {

    display: flex;

    justify-content: center;

    flex-wrap: wrap;

    gap: 10px;

    margin-top: 30px;

    max-width: 1100px;

    margin-left: auto;

    margin-right: auto;
}


.nav-btn {

    padding: 15px 25px;

    background: transparent;

    border: none;

    color: #94a3b8;

    font-weight: 600;

    font-size: 13px;

    cursor: pointer;

    transition: color 0.2s;

    text-transform: uppercase;
}


.nav-btn:hover {

    color: #475569;
}


/* =====================================================
   RESPONSIVE
   ===================================================== */

@media (max-width: 900px) {

    .controller {

        grid-template-columns: 1fr;
    }

    .panel {

        padding: 20px;
    }
}

</style>


<script>

/* =====================================================
   WEBSOCKET
   ===================================================== */

let socket = null;


/* =====================================================
   CONNECT
   ===================================================== */

function connect() {

    socket =
        new WebSocket(
            `ws://${location.hostname}:81/`
        );


    socket.onopen = () => {

        console.log(
            "WebSocket connected"
        );

        setStatus(true);

        send("obstacle_status");
    };


    socket.onclose = () => {

        console.log(
            "WebSocket disconnected"
        );

        setStatus(false);

        /*
           Thu ket noi lai sau 1 giay
        */

        setTimeout(
            connect,
            1000
        );
    };


    socket.onerror = (err) => {

        console.log(
            "WebSocket Error:",
            err
        );
    };


    socket.onmessage = ({ data }) => {

        console.log(
            "ESP32:",
            data
        );

        if (
            typeof data === "string" &&
            data.startsWith("SENSOR|")
        ) {

            updateObstaclePanel(
                data.split("|")
            );
        }
    };
}


/* =====================================================
   CONNECTION STATUS
   ===================================================== */

function setStatus(connected) {

    const status =
        document.getElementById(
            "status"
        );

    const dot =
        document.querySelector(
            ".status-dot"
        );


    if (connected) {

        status.textContent =
            "CONNECTED";

        dot.style.background =
            "#10b981";

    }
    else {

        status.textContent =
            "DISCONNECTED";

        dot.style.background =
            "#ef4444";
    }
}


/* =====================================================
   SEND COMMAND
   ===================================================== */

function send(cmd) {

    if (
        socket &&
        socket.readyState === WebSocket.OPEN
    ) {

        console.log(
            "SEND:",
            cmd
        );

        socket.send(cmd);
    }
    else {

        console.log(
            "WebSocket not connected"
        );
    }
}


/* =====================================================
   OBSTACLE SENSOR TELEMETRY
   SENSOR|cm|zone|forwardLocked|safetyEnabled|mode|action
   ===================================================== */

function updateObstaclePanel(parts) {

    const distance = Number(parts[1]);

    const zone = parts[2] || "UNAVAILABLE";

    const forwardLocked = parts[3] === "1";

    const safetyEnabled = parts[4] === "1";

    const mode = parts[5] || "IDLE";

    const action = parts[6] || "";

    const reading = document.getElementById(
        "sensor-reading"
    );

    const actionLabel = document.getElementById(
        "sensor-action"
    );

    const safetyButton = document.getElementById(
        "sensor-safety"
    );

    const shownDistance = distance >= 0
        ? distance.toFixed(1) + " cm"
        : "-- cm";

    reading.textContent =
        shownDistance + " • " + zone;

    let color = "#0f766e";

    if (zone === "WARNING") {

        color = "#b45309";
    }
    else if (
        zone === "BLOCKED" ||
        zone === "DANGER" ||
        zone === "UNAVAILABLE"
    ) {

        color = "#b91c1c";
    }

    reading.style.color = color;

    actionLabel.textContent =
        "MODE: " + mode +
        " • " + action.replaceAll("_", " ") +
        (forwardLocked
            ? " • FORWARD LOCKED"
            : " • FORWARD READY");

    safetyButton.textContent = safetyEnabled
        ? "OBSTACLE SAFETY: ON"
        : "OBSTACLE SAFETY: OFF";

    safetyButton.classList.toggle(
        "off",
        !safetyEnabled
    );
}


function toggleObstacleSafety() {

    send("obstacle_safety_toggle");
}


/* =====================================================
   CALIBRATE SERVOS
   ===================================================== */

function calibrateServos() {

    /*
       Canh bao truoc khi servo ve 90 do.

       calibrate_servos da co san
       trong Spiderbot_lib.ino.
    */

    const ok = confirm(
        "CALIBRATE SERVOS?\n\n" +
        "Robot se dua 12 servo ve vi tri calibration.\n" +
        "Hay nhac robot len khoi mat dat truoc khi tiep tuc."
    );


    if (ok) {

        send(
            "calibrate_servos"
        );
    }
}

</script>

</head>


<body onload="connect()">


<!-- =====================================================
     HEADER
     ===================================================== -->

<div class="header">

    <div class="status-indicator">

        <span class="status-dot"></span>

        <span id="status">
            CONNECTING...
        </span>

    </div>


    <div class="header-icons">

        <span>
            WI-FI
        </span>

        <!--
            PIN AO
            Khong lien quan ADC cua ESP32
        -->

        <span
            id="bat"
            class="battery-header"
        >
            BATT 100%
        </span>

    </div>

</div>


<!-- =====================================================
     TITLE
     ===================================================== -->

<div class="title">

    ROBOT RX-7

</div>


<!-- =====================================================
     MAIN CONTROLLER
     ===================================================== -->

<div class="controller">


    <!-- =================================================
         LEFT PANEL
         ================================================= -->

    <div class="panel">


        <div class="dpad">


            <div class="dpad-empty">
            </div>


            <button
                class="dpad-btn"
                onclick="send('forward3')"
            >
                FORWARD
            </button>


            <div class="dpad-empty">
            </div>



            <button
                class="dpad-btn"
                onclick="send('turn_left3')"
            >
                LEFT
            </button>


            <button
                class="dpad-btn dpad-center"
                onclick="send('stop')"
            >
                STOP
            </button>


            <button
                class="dpad-btn"
                onclick="send('turn_right3')"
            >
                RIGHT
            </button>



            <div class="dpad-empty">
            </div>


            <button
                class="dpad-btn"
                onclick="send('backward3')"
            >
                BACKWARD
            </button>


            <div class="dpad-empty">
            </div>


        </div>


        <!--
            Hai nut nay dung command
            da co san trong firmware.
        -->

        <div class="mode-select">


            <button
                class="mode-btn"
                onclick="send('stand')"
            >
                STAND
            </button>


            <button
                class="mode-btn"
                onclick="send('sit')"
            >
                SIT
            </button>


        </div>


    </div>



    <!-- =================================================
         MIDDLE PANEL
         PIN AO + STOP
         ================================================= -->

    <div class="panel">


        <div class="battery-panel">


            <div class="battery-title">

                BATTERY 100%

            </div>


            <div class="battery-bar">

                <div class="battery-fill">
                </div>

            </div>


            <div class="battery-info">

                7.40 V • OK

            </div>


            <div class="fake-label">

                SIMULATED BATTERY

            </div>


        </div>


        <div class="sensor-panel">

            <div class="sensor-title">

                FRONT SENSOR

            </div>


            <div
                id="sensor-reading"
                class="sensor-reading"
            >

                -- cm • STARTING

            </div>


            <div
                id="sensor-action"
                class="sensor-action"
            >

                WAITING FOR SENSOR

            </div>


            <button
                id="sensor-safety"
                class="sensor-safety-btn"
                onclick="toggleObstacleSafety()"
            >

                OBSTACLE SAFETY: ON

            </button>

        </div>


        <button
            class="stop-btn"
            onclick="send('stop')"
        >
            STOP
        </button>


    </div>



    <!-- =================================================
         RIGHT PANEL
         ================================================= -->

    <div class="panel">


        <div class="button-grid">


            <button
                class="action-btn btn-action"
                onclick="send('demo')"
            >
                DEMO
            </button>


            <button
                class="action-btn btn-system"
                onclick="send('reset')"
            >
                RESET
            </button>


            <button
                class="action-btn btn-back"
                onclick="send('backward3')"
            >
                BACK
            </button>


            <button
                class="action-btn btn-wave"
                onclick="send('wave')"
            >
                WAVE
            </button>


            <!-- =========================================
                 CALIBRATE SERVOS
                 Gui command:
                 calibrate_servos
                 ========================================= -->

            <button
                class="action-btn btn-calibrate"
                onclick="calibrateServos()"
            >
                CALIBRATE SERVOS
            </button>


        </div>


    </div>


</div>



<!-- =====================================================
     BOTTOM NAVIGATION
     ===================================================== -->

<div class="bottom-nav">


    <button
        class="nav-btn"
        onclick="send('stand')"
    >
        HOME
    </button>


    <button
        class="nav-btn"
        onclick="send('dance')"
    >
        DANCE
    </button>


    <button
        class="nav-btn"
        onclick="send('fight')"
    >
        FIGHT
    </button>


    <button
        class="nav-btn"
        onclick="send('roll')"
    >
        ROLL
    </button>


    <button
        class="nav-btn"
        onclick="send('watchout')"
    >
        WATCH
    </button>


    <button
        class="nav-btn"
        onclick="send('handwave')"
    >
        HAND WAVE
    </button>


</div>


</body>

</html>

)rawliteral";

#endif
