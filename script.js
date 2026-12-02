
const $ = (id) => document.getElementById(id);

var baseHost  = document.location.origin;


$('startButton').addEventListener("click", () => {
    
    if ( !confirm("Are you sure you want to start monitoring?") ) return;

    console.log("Start Monitoring");
});

$('stopButton').addEventListener("click", () => {
    console.log("Stop Monitoring");
});

function showCurrentTime() {
    document.getElementById("currentTimeRow").hidden = false;
    document.getElementById("setTimeRow").hidden     = true;
}

function showTimeSelection() {
    document.getElementById("currentTimeRow").hidden = true;
    document.getElementById("setTimeRow").hidden     = false;
}

function formatDateTime(date) {
    const months = ["Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"];

    const pad = value => String(value).padStart(2, '0');

    return (    pad(date.getDate()) + " " +
                months[date.getMonth()] + " " +
                date.getFullYear() + " " +
                pad(date.getHours()) + ":" +
                pad(date.getMinutes()) + ":" +
                pad(date.getSeconds())
           );
}

const gainLabels = [
    "NAN mV",
    " mV",
    "\u00D7 10\u207B\u00B9 mV",
    "\u00D7 10\u207B\u00B2 mV",
    "\u00D7 10\u207B\u00B3 mV",
    "\u00D7 10\u207B\u2074 mV"
];

$('setTimeButton').addEventListener("click", async () => {

    const dateValue = $('selectedDate').value;
    const timeValue = $('selectedTime').value;

    if (!dateValue || !timeValue) {
        alert("Please select date and time");
        return;
    }

    const [year, month, day]     = dateValue.split("-").map(Number);
    const [hour, minute, second] = timeValue.split(":").map(Number);

    const date = new Date( year, month - 1, day, hour, minute, second );

    const dateTimeString = formatDateTime(date);

    console.log(dateTimeString);

    try {
        const response = await fetch(`${baseHost}/settime`, {  method: "POST",
                                                               headers: {  "Content-Type": "text/plain"
                                                                        },
                                                               body: dateTimeString
                                                            }
                                    );

        if (!response.ok) {
            throw new Error("HTTP error: " + response.status);
        }

        alert("Date and time updated successfully");

        // Optionally refresh the displayed time.
        await queryServerTime();
    }
    catch (error) {
        console.error("Failed to set date and time:", error);
        alert("Failed to update date and time");
    }
});


let timeQueryInterval = null;

async function queryServerTime()
{
    try
    {
        const response = await fetch(`${baseHost}/gettime`, {  method: "GET",
                                                               cache: "no-store"
                                                            });

        if (response.status == 200)
        {
            const dateTime = await response.text();
            $('currentTimeText').textContent = dateTime;

            showCurrentTime();

            return true;
        }
        else if (response.status == 503)
        {
            showTimeSelection();
            return false;
        }
        else
        {
            throw new Error("Server returned " + response.status);
        }

    }
    catch (error)
    {
        console.error("Time query failed:", error);
        return false;
    }
}

async function queryServerVoltage()
{
    try
    {
        const response = await fetch(`${baseHost}/getvoltage`, {  method: "GET",
                                                                  cache: "no-store"
                                                               });

        if (response.status == 200)
        {
            const strVoltage = await response.text();
            $('voltage').textContent = strVoltage;

            return true;
        }
        else if (response.status == 503)
        {
            $('voltage').textContent = "Current: ADS unavailable";
            $('vacuum').textContent  = "Vacuum: unknown";
            return false;
        }
        else
        {
            throw new Error("Server returned " + response.status);
        }

    }
    catch (error)
    {
        console.error("Voltage query failed:", error);
        return false;
    }
}


async function ONinitialize()
{
    const successTime = await queryServerTime();

    if (successTime)
    {
        // Update time every second
        timeQueryInterval = setInterval(queryServerTime, 1000);
    }

    const successVoltage = await queryServerVoltage();

    if (successVoltage)
    {
        // Update time every second
        timeQueryInterval = setInterval(queryServerVoltage, 1000);
    }
}

// Query server when page has loaded
document.addEventListener("DOMContentLoaded", ONinitialize);
