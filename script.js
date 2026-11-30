
const $ = (id) => document.getElementById(id);

var baseHost         = document.location.origin;


function fetchUrl(url, cb)
{
    fetch(url)
        .then(function(response)
        {
            if (response.status !== 200) { cb(response.status, response.statusText); }
            else {
                response.text()
                    .then(function(data) { cb(200, data); })
                    .catch(function(err) { cb(-1, err); });
            }
        })
        .catch(function(err) { cb(-1, err); });
}


const hide = el => {
    el.classList.add('hidden');
}
const show = el => {
    el.classList.remove('hidden');
}

const disable = el => {
    el.classList.add('disabled');
    el.disabled = true;
}

const enable = el => {
    el.classList.remove('disabled');
    el.disabled = false;
}

const updateGUIvalue = (el, value, updateRemote) => {

    updateRemote = updateRemote == null ? true : updateRemote;

    let initialValue;
    if (el.type === 'checkbox')
    {
        initialValue = el.checked;
        value = !!value;
        el.checked = value;
    }
    else
    {
        initialValue = el.value;
        el.value = value;
    }

    if (updateRemote && initialValue !== value) {
        updateDeviceParam(el);
    }
    else if (!updateRemote)
    {
        if (el.id === "aec") {
            value ? hide(exposure) : show(exposure);
        }
        else if (el.id === "agc")
        {
            if (value) {
                show(gainCeiling);
                hide(agcGain);
            }
            else
            {
                hide(gainCeiling);
                show(agcGain);
            }
        }
        else if (el.id === "awb_gain") {
            value ? show(wb) : hide(wb);
        }
        else if (el.id == "led_intensity") {
            value > -1 ? show(ledGroup) : hide(ledGroup);
        }
    }
}


function updateDeviceParam(el) {

    let value;

    switch (el.type)
    {
        case 'checkbox':
            value = el.checked ? 1 : 0;
            break
        case 'number':
            value = parseFloat(el.value);
            break
        case 'range':
        case 'select-one':
            value = el.value;
            break
        case 'button':
        case 'submit':
            value = '1';
            break
        default:
            return
    }

    const query = `${baseHost}/control?var=${el.id}&val=${value}`;

    fetch(query)
      .then(response => { 
          console.log(`request to ${query} finished, status: ${response.status}`);
      })
}


const ledGroup    = $('led-group');
const agc         = $('agc');
const agcGain     = $('agc_gain-group');
const gainCeiling = $('gainceiling-group');
const aec         = $('aec');
const exposure    = $('aec_value-group');
const awb         = $('awb_gain');
const wb          = $('wb_mode-group');

//=================================================================================

document.addEventListener('DOMContentLoaded', function (event)
{
    // Attach on change action for register elements
    document
      .querySelectorAll('.reg-action')
      .forEach(el => {
          if (el.type === 'text') {
              el.onkeyup = function(e) { if (e.keyCode == 13) { setRegValue(el); }  }
          }
          else {
              el.onchange = () => setRegValue(el);
          }
      })


    // read initial values
    fetch(`${baseHost}/status`)
        .then(function(response) { return response.json(); })
        .then(function(state) {
            document
                .querySelectorAll('.default-action')
                    .forEach( el => { updateGUIvalue(el, state[el.id], false); } );

            document
                .querySelectorAll('.reg-action')
                    .forEach(el => {
                        let reg = el.attributes.reg ? parseInt(el.attributes.reg.nodeValue) : 0;
                        if (reg == 0) { return; }

                        updateRegValue(el, state['0x' + reg.toString(16)], false);
                    })
        });



    // Attach default on change action
    document
      .querySelectorAll('.default-action')
      .forEach(el => { el.onchange = () => updateDeviceParam(el); })

    // Custom actions

    // Gain
    agc.onchange = () => {
        updateDeviceParam(agc);
        if (agc.checked)
        {
            show(gainCeiling);
            hide(agcGain);
        }
        else
        {
            hide(gainCeiling);
            show(agcGain);
        }
    }

    // Exposure
    aec.onchange = () => {
        updateDeviceParam(aec);
        aec.checked ? hide(exposure) : show(exposure);
    }

    // AWB
    awb.onchange = () => {
        updateDeviceParam(awb);
        awb.checked ? show(wb) : hide(wb);
    }

})
