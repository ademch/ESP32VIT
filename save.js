

$('downloadLogButton').onclick = async () => {

    try {
        const response = await fetch('/getlog');

        if (!response.ok) {
            throw new Error(`HTTP error: ${response.status}`);
        }

        const blob = await response.blob();

        const link = document.createElement('a');
        link.href = URL.createObjectURL(blob);

        var d = new Date();
        link.download = d.getFullYear() + "-" +
                        ("0" + (d.getMonth() + 1)).slice(-2) + "-" +
                        ("0" + d.getDate()).slice(-2) + "_" +
                        ("0" + d.getHours()).slice(-2) + "h" +
                        ("0" + d.getMinutes()).slice(-2) + "m" +
                        ("0" + d.getSeconds()).slice(-2) + "s_log.txt";

        document.body.appendChild(link);
            link.click();
        document.body.removeChild(link);

        setTimeout(() => URL.revokeObjectURL(link.href), 1000);
    }
    catch (e) {
        console.error("Log download failed:", e);
    }
}
