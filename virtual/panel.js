// SPDX-License-Identifier: GPL-3.0-only
"use strict";
const $ = (id) => document.getElementById(id);
const form = document.querySelector("form");
const keys = ["left", "right", "lever"];
const fields = ["mode", "invert", "step", "limit", "fast", "confirm", ...keys];
const functions = ["Light", "Bell", "Whistle", "F3", "F4", "F5", "F6", "F7"];
const names = ["Unused", ...functions, "Renew"];
const menu = ["Locomotive", "Functions", "Status", "Settings"];
const buttons = [...document.querySelectorAll("#keys button")];
let record,
  angle = 0,
  queue = [],
  pending = false,
  drag;
for (const id of keys) {
  names.forEach((name, i) => {
    if (id === "lever" && i === 9) return;
    $(id).add(new Option(name, i - 1));
  });
}
for (let i = 0; i < 8; i++) {
  const slot = document.createElement("span");
  slot.textContent = "F" + i;
  $("slots").append(slot);
}
function populate(values) {
  fields.forEach((id, i) => {
    const el = $(id);
    if (el.type === "checkbox") el.checked = !!values[i];
    else el.value = values[i];
  });
}
let token,
  offline = false;
$("units").onchange = () => send("select " + $("units").value);
function linked(s) {
  token = s.token;
  const c = s.control;
  $("linked").hidden = false;
  if (!$("units").options.length)
    s.names.forEach((name, i) => $("units").add(new Option(name, i)));
  $("units").value = s.slot;
  $("units").disabled = s.locked;
  $("loco").textContent = s.names[s.slot];
  const mine = c.owner === "handheld",
    web = c.owner === "web";
  const waiting = c.requesterLabel,
    ownRequest = waiting === "Handheld";
  const stopped = s.speed === 0 && s.motion === 1 && !c.demand;
  const active = mine && c.state === "accepted";
  const busy = s.trip || c.handheldRevoked;
  $("state").textContent = s.trip
    ? "TRIP"
    : c.state === "uncertain"
      ? "UNCERTAIN"
      : mine
        ? "HANDHELD"
        : web
          ? "BROWSER"
          : c.offered === "web"
            ? "WEB OFFER"
            : c.offered === "handheld"
              ? "INVITED"
              : "OFF DUTY";
  $("owner").textContent = [
    c.decoderId,
    c.actorLabel || "No owner",
    waiting ? "Requested by " + waiting : "",
    c.reservedLabel ? "Reserved for " + c.reservedLabel : "",
    s.speed == null ? "Speed unknown" : "Speed " + s.speed / 10 + "%",
  ]
    .filter(Boolean)
    .join(" · ");
  const visible = {
    offer: c.owner === "none" && c.offered === "none",
    claim: c.offered === "handheld",
    request: web && !waiting,
    cancel: ownRequest,
    approve: mine && waiting,
    decline: mine && waiting,
    handoff: mine && !waiting,
    keep: mine,
  };
  for (const b of document.querySelectorAll("#transfer button")) {
    const a = b.dataset.action;
    b.hidden = !visible[a];
    b.disabled =
      busy || ((a === "approve" || a === "handoff") && (!active || !stopped));
  }
  form.querySelector("button").disabled = s.locked;
  if (s.notice) $("notice").textContent = s.notice;
  if (!s.page) {
    if (!active) {
      $("value").textContent = web ? c.demand / 10 + "%" : "No control";
      $("detail").textContent = web
        ? "BROWSER DEMAND"
        : c.offered === "handheld"
          ? "READY TO TAKE"
          : "HANDHELD IDLE";
    }
    $("hint").textContent = c.handheldRevoked
      ? "Handheld access revoked. Stop remains available."
      : s.trip
        ? "Clear the fault at the decoder bench."
        : c.state === "uncertain"
          ? "Acknowledgement missing. Stop and verify at the decoder."
          : active
            ? (!stopped
                ? "Press the dial for zero and wait for standstill before handoff."
                : "Drive with the dial or transfer at rest.") +
              " Renew within 10 seconds of the last command."
            : web
              ? "Request control here, then approve in the browser at standstill."
              : c.offered === "web"
                ? "Take control in Throttle → Decoder bench."
                : c.offered === "handheld"
                  ? "Take control to start at zero."
                  : "Offer control, then take it to start at zero.";
  }
  $("pulseInfo").textContent =
    "Lever requires a pulsed slot. " +
    s.profile
      .map((v, i) => (v.enabled && v.pulse ? "F" + i + " " + v.label : ""))
      .filter(Boolean)
      .join(", ");
}
function render(s) {
  if (s.error) {
    $("notice").textContent = s.error;
    throw Error(s.error);
  }
  if (
    s.profile &&
    (offline || token?.split(":")[0] !== s.token.split(":")[0])
  ) {
    s.profile.forEach((slot, i) => {
      functions[i] = slot.enabled ? slot.label : "Disabled";
      names[i + 1] = functions[i];
      keys.forEach((id) => {
        $(id).options[i + 1].textContent = "F" + i + " · " + functions[i];
      });
    });
  }
  const [, , switched, inverted, , , , confirm, ...bindings] = s.record
    .split(" ")
    .map(Number);
  if (record !== s.record) {
    record = s.record;
    populate(record.split(" ").slice(2).map(Number));
    form.querySelector("button").disabled = false;
  }
  const ready = s.status === 2;
  $("state").textContent = [
    "OFF DUTY",
    "WAITING",
    "ACTIVE " + s.seconds + "s",
    "REJECTED",
    "EXPIRED",
  ][s.status];
  $("reverse").hidden = !switched;
  $("reverse").textContent = s.reverse
    ? "Reverse · Switch to forward"
    : "Forward · Switch to reverse";
  const c = s.cursor;
  let title = s.demand / 10 + "%",
    detail = s.demand === 0 ? "AT REST" : s.demand > 0 ? "FORWARD" : "REVERSE";
  let hint = ready
    ? "Press the dial to brake to zero. Control expires after 30 seconds without a command."
    : "Press Menu, then press the dial twice to take control of locomotive 77.";
  if (ready && !s.demand)
    hint =
      (switched
        ? "Select direction, then increase demand."
        : inverted
          ? "Turn left for forward or right for reverse."
          : "Turn right for forward or left for reverse.") +
      (confirm ? " Click at rest before changing direction." : "") +
      " Step " +
      s.step / 10 +
      "% per detent.";
  if (s.status >= 3)
    hint = "Press Stop to clear the session, then select the locomotive again.";
  if (!ready) {
    title = "No control";
    detail = s.status >= 3 ? "PRESS STOP" : "MENU → LOCOMOTIVE";
  }
  if (s.page && s.status < 3) {
    title = [
      null,
      menu[c],
      s.names?.[s.slot] ?? "Locomotive 77",
      functions[c],
      c ? "Demand limit" : "Control",
      ["2.5%", "5%", "10%"][c],
    ][s.page];
    detail = [
      null,
      c + 1 + " / 4  ·  PRESS TO OPEN",
      ready ? "IN CONTROL" : "PRESS TO TAKE CONTROL",
      "F" +
        c +
        "  ·  " +
        ((s.profile ? s.profile[c].pulse : c === 2)
          ? "PULSE"
          : s.active & (1 << c)
            ? "ON"
            : "OFF"),
      c ? record.split(" ")[5] / 10 + "%" : $("state").textContent,
      "SET STEP PER DETENT",
    ][s.page];
    hint =
      "Turn to browse, press the dial to select. Menu / Back returns one level.";
  }
  $("value").textContent = title;
  $("value").classList.toggle("speed", ready && !s.page);
  $("detail").textContent = detail;
  if ($("hint").textContent !== hint) $("hint").textContent = hint;
  [...$("slots").children].forEach((el, i) =>
    el.classList.toggle("on", !!(s.active & (1 << i))),
  );
  buttons.forEach((b, i) => {
    const k = bindings[i];
    b.querySelector("span").textContent = names[k + 1];
    b.setAttribute(
      "aria-pressed",
      String(
        k >= 0 &&
          k < 8 &&
          !!(s.active & (1 << k)) &&
          (i !== 2 || (s.profile ? s.profile[k].pulse : k === 2)),
      ),
    );
  });
  if (offline) $("notice").textContent = "";
  offline = false;
  if (s.control) linked(s);
}
async function send(cmd) {
  if (offline && cmd !== "stop" && cmd !== "read") return;
  if (cmd === "stop") {
    queue = [];
    drag = null;
  }
  if (cmd === "read" && pending) return;
  if (cmd !== "read") $("notice").textContent = "";
  queue.push(token && cmd !== "read" ? token + " " + cmd : cmd);
  if (pending) return;
  pending = true;
  try {
    while (queue.length) {
      const action = queue.shift();
      const response = await fetch("/input", {
        method: "POST",
        body: action,
        signal: AbortSignal.timeout(2500),
      });
      if (!response.ok) throw Error();
      const state = await response.json();
      if (!state) {
        window.alert(
          "Profile rejected or changed. Review the current settings.",
        );
        record = null;
      } else render(state);
    }
  } catch {
    // A failed read or drive must not discard a Stop queued behind it.
    const stop = queue.find(
      (action) => action === "stop" || action.endsWith(" stop"),
    );
    queue = [];
    if (stop) {
      try {
        await fetch("/input", {
          method: "POST",
          body: stop,
          signal: AbortSignal.timeout(1500),
        });
      } catch {
        /* No acknowledgement. Keep the display offline. */
      }
    }
    offline = true;
    $("units").disabled = true;
    $("owner").textContent = "";
    for (const el of document.querySelectorAll("#transfer button"))
      el.disabled = true;
    $("state").textContent = "OFFLINE";
    $("value").textContent = "No signal";
    $("detail").textContent = "";
    $("hint").textContent =
      $("notice").textContent ||
      "Check the local simulator. Inputs are never replayed.";
  } finally {
    pending = false;
  }
}
function turn(n) {
  angle += n * 9;
  $("dial").firstElementChild.style.transform = "rotate(" + angle + "deg)";
  send("turn " + n);
}
for (const b of document.querySelectorAll("[data-action]")) {
  b.onclick = (e) => {
    const cmd = b.dataset.action;
    if (cmd.startsWith("turn "))
      turn(Number(cmd.slice(5)) * (e.shiftKey ? 4 : 1));
    else send(cmd);
  };
}
const dial = $("dial");
dial.onpointerdown = (e) => {
  if (e.button || !e.isPrimary) return;
  dial.setPointerCapture(e.pointerId);
  drag = { id: e.pointerId, y: e.clientY, moved: false };
};
dial.onpointermove = (e) => {
  if (drag?.id !== e.pointerId) return;
  const n = Math.trunc((drag.y - e.clientY) / 12);
  if (n) {
    drag.moved = true;
    drag.y -= n * 12;
    turn(n);
  }
};
dial.onpointerup = (e) => {
  if (drag?.id === e.pointerId && !drag.moved) send("press");
  drag = null;
};
dial.onpointercancel = () => (drag = null);
dial.onclick = (e) => {
  if (!e.detail) send("press");
};
dial.addEventListener(
  "wheel",
  (e) => {
    e.preventDefault();
    if (e.deltaY) turn(-Math.sign(e.deltaY) * (e.shiftKey ? 4 : 1));
  },
  { passive: false },
);
document.addEventListener("keydown", (e) => {
  if (e.altKey || e.metaKey || e.ctrlKey) return;
  if (e.key === "Escape") {
    e.preventDefault();
    if (!e.repeat) send("stop");
    return;
  }
  if (form.contains(e.target)) return;
  if (["ArrowLeft", "ArrowRight"].includes(e.key)) {
    e.preventDefault();
    turn((e.key === "ArrowLeft" ? -1 : 1) * (e.shiftKey ? 4 : 1));
  } else if (!e.repeat && e.key.toLowerCase() === "m") send("menu");
});
form.onreset = (e) => {
  e.preventDefault();
  populate([0, 0, 25, 1000, 1, 0, 0, 1, 2]);
};
form.onsubmit = (e) => {
  e.preventDefault();
  const values = fields.map((id) =>
    $(id).type === "checkbox" ? Number($(id).checked) : Number($(id).value),
  );
  send("apply " + record.split(" ").slice(0, 2).concat(values).join(" "));
};
send("read");
setInterval(() => send("read"), 200);
