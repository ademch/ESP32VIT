
const $ = (id) => document.getElementById(id);

var baseHost  = document.location.origin;


$('startButton').addEventListener("click", async () => {
    
    if ( !confirm("Are you sure you want to start monitoring?") ) return;

    try
    {
        const response = await fetch(`${baseHost}/status`, {  method: "GET",
                                                              cache: "no-store"
                                                           });

        if (!response.ok)
            throw new Error(`HTTP error: ${response.status}`);

        const status = await response.json();

    }
    catch (error)
    {
        console.error("Status query failed:", error);
        return false;
    }

    console.log(status);

    // Access individual fields
    const bMonitoringInProgress = status.VIT_monitoringInProgress === 1;
    const bRTConline            = status.RTC_bOnline === 1;
    const bRTCtimeIsGood        = status.RTC_bTimeIsGood === 1;
    const bADSonline            = status.ADS_bOnline;
    const bSDcardPresent        = status.bSDcardPresent === 1;

    if (bMonitoringInProgress)
    {
        alert("Monitoring has been already started");
        return;
    }

    if (!bRTConline)
    {
        if (!confirm("Real Time chip is dead. Do you want to continue without logging?"))
            return;
    }

    if (!bRTCtimeIsGood && bSDcardPresent)
    {
        alert("Setup realtime clock before starting monitoring session");
        return;
    }

    if (!bSDcardPresent)
    {
        if (!confirm("SD card is not present. Do you want to continue without logging?"))
            return;
    }


    console.log("Starting Monitoring...");

    $('gas-combobox').disabled = true;

    const gasIdx = $('gas-combobox').selectedOptions[0].dataset.idx;

    try
    {
        const response = await fetch(`${baseHost}/startMonitoring`, {  method: "POST",
                                                                       headers: {   "Content-Type": "application/x-www-form-urlencoded"
                                                                                },
                                                                       body: `gasIdx=${encodeURIComponent(gasIdx)}`,
                                                                       cache: "no-store"
                                                                    });

        if (!response.ok)
            throw new Error(`HTTP error: ${response.status}`);

    }
    catch (error)
    {
        console.error("Start query failed:", error);
        return false;
    }

    console.log("done");
});



$('stopButton').addEventListener("click", async () => {
    try
    {
        const response = await fetch(`${baseHost}/status`, {  method: "GET",
                                                              cache: "no-store"
                                                           });

        if (!response.ok)
            throw new Error(`HTTP error: ${response.status}`);

        const status = await response.json();

        console.log(status);

        // Access individual fields
        const bMonitoringInProgress = status.VIT_monitoringInProgress === 1;

        if (!bMonitoringInProgress)
        {
            alert("Monitoring has not been started");
            return;
        }

        $('gas-combobox').disabled = false;
    }
    catch (error)
    {
        console.error("Status query failed:", error);
        return false;
    }

    console.log("Stopping Monitoring...");

    try
    {
        const response = await fetch(`${baseHost}/stopMonitoring`, {  method: "POST",
                                                                      cache: "no-store"
                                                                   });

        if (!response.ok)
            throw new Error(`HTTP error: ${response.status}`);

    }
    catch (error)
    {
        console.error("Stop query failed:", error);
        return false;
    }

    console.log("done");
});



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
    " mV",                      // 0 value corresponds to "0" calibration mode on VIT 
    " mV",                      // 1 mV
    "\u00D7 10\u207B\u00B9 mV", // x 10^-1 mV
    "\u00D7 10\u207B\u00B2 mV", // x 10^-2 mV
    "\u00D7 10\u207B\u00B3 mV", // x 10^-3 mV
    "\u00D7 10\u207B\u2074 mV"  // x 10^-4 mV
];

const gainScale = [1, 1, 10, 100, 1000, 10000];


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

        if (!response.ok)
        {
            throw new Error("HTTP error: " + response.status);
        }

        alert("Date and time updated successfully");

        // Optionally refresh the displayed time.
        await queryServerTime();
    }
    catch (error)
    {
        console.error("Failed to set date and time:", error);
        alert("Failed to update date and time");
    }
});


let timeQueryInterval = null;

async function queryServerStatus()
{
    try
    {
        const response = await fetch(`${baseHost}/status`, {  method: "GET",
                                                              cache: "no-store"
                                                           });

        if (!response.ok)
            throw new Error(`HTTP error: ${response.status}`);

        const status = await response.json();

        console.log(status);

        // Access individual fields
        const bMonitoringInProgress = status.VIT_monitoringInProgress === 1;
        const iVitGain              = status.VIT_gain;

        const bRTConline            = status.RTC_bOnline === 1;
        const bRTCtimeIsGood        = status.RTC_bTimeIsGood === 1;
        const strRTCdateTime        = status.RTC_strDateTime;
        const fTemperature          = status.RTC_fTemperature;

        const bADSonline            = status.ADS_bOnline;
        const fADSvoltage           = status.ADS_fVoltage;

        const bSDcardPresent        = status.bSDcardPresent === 1;


        if (bRTConline)
        {
            if (bRTCtimeIsGood)
            {
                $('currentTimeText').textContent = strRTCdateTime;

                $('currentTimeRow').hidden = false;
                $('setTimeRow').hidden     = true;
            }
            else
            {
                $('currentTimeRow').hidden = true;
                $('setTimeRow').hidden     = false;
            }

            $('temperature').textContent   = fTemperature.toFixed(2) + " \u00B0C";
        }
        else
        {
            $('currentTimeRow').hidden = true;
            $('setTimeRow').hidden     = true;
        }

        if (bADSonline)
        {
            $('startButton').disabled = false;
            $('stopButton').disabled  = false;

            if (bMonitoringInProgress)
            {
                const fADSVoltageScaled = fADSvoltage * gainScale[iVitGain];

                $('voltage').textContent = fADSVoltageScaled.toFixed(2) + gainLabels[iVitGain];
            }
        }
        else
        {
            $('startButton').disabled = true;
            $('stopButton').disabled  = true;
        }

        return true;
    }
    catch (error)
    {
        console.error("Status query failed:", error);
        return false;
    }
}



async function ONinitialize()
{
    const success = await queryServerStatus();

    if (success)
    {
        // Update GUI every second
        timeQueryInterval = setInterval(queryServerTime, 1000);
    }

}

// Query server when page has loaded
document.addEventListener("DOMContentLoaded", ONinitialize);
