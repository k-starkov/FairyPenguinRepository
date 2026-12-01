let selectedFriendID = null;
let currentUserID = null;
let currentUser = null;
let allFriends = [];
let stickToBottom = true;

// tailwind classes for the friends list and the message bubbles
const FRIEND_ROW =
    "flex items-center gap-[clamp(10px,1.1vw,16px)] w-full p-[clamp(8px,1vw,14px)] " +
    "rounded-[clamp(14px,1.6vw,22px)] text-left font-normal text-[#111827] dark:text-[#F9FAFB] forest:text-[#172033] dark:forest:text-[#F0FDF4] " +
    "hover:bg-[#5EEAD4]/30 dark:hover:bg-[#0D9488]/30 cursor-pointer forest:hover:bg-[#6EE7B7]/30 dark:forest:hover:bg-[#059669]/30";

const FRIEND_ROW_ACTIVE = [
    "bg-linear-to-r", "from-[#5EEAD4]/70", "forest:from-[#6EE7B7]/70", "to-[#5EEAD4]/35", "forest:to-[#6EE7B7]/35",
    "dark:from-[#0D9488]", "dark:forest:from-[#059669]", "dark:to-[#0D9488]/60", "dark:forest:to-[#059669]/60", "friend-active"
];

const AVATAR_BIG = "shrink-0 size-[clamp(52px,4.8vw,80px)] rounded-full object-cover";
const AVATAR_SMALL = "shrink-0 size-[clamp(36px,3.6vw,54px)] rounded-full object-cover";
const FRIEND_NAME = "font-bold text-[clamp(16px,1.5vw,23px)] truncate";
const FRIEND_TIME = "friend-sub shrink-0 text-[clamp(12px,1.05vw,16px)] font-normal text-[#6B7280] dark:text-[#9CA3AF]";
const FRIEND_PREVIEW = "friend-sub truncate text-[clamp(13px,1.15vw,18px)] font-normal text-[#6B7280] dark:text-[#9CA3AF]";
const FRIEND_BADGE =
    "shrink-0 min-w-6 h-6 px-1.5 rounded-full grid place-items-center text-xs font-bold " +
    "bg-[#0D9488] text-white dark:bg-[#5EEAD4] dark:text-[#111827] forest:bg-[#059669] dark:forest:bg-[#6EE7B7] dark:forest:text-[#101C19]";

const MSG_ROW = "flex items-start gap-[clamp(10px,1vw,16px)]";
const MSG_ROW_SENT = " flex-row-reverse";
const MSG_COL = "flex flex-col gap-1.5 max-w-[min(82%,640px)]";
const MSG_COL_SENT = " items-end";
const BUBBLE =
    "px-[clamp(18px,2vw,30px)] py-[clamp(12px,1.3vw,18px)] rounded-3xl " +
    "text-[clamp(14px,1.3vw,19px)] font-medium leading-snug break-words bg-linear-to-br ";
const BUBBLE_RECEIVED =
    "from-[#EEF2F8] to-[#DFE7F3] text-[#111827] dark:from-white/10 dark:to-white/5 dark:text-[#F9FAFB] forest:from-[#F2F0E8] forest:to-[#E7E4D9] forest:text-[#172033] dark:forest:text-[#F0FDF4] dark:forest:from-white/10 dark:forest:to-white/5";
const BUBBLE_SENT =
    "from-[#7FF3DF] to-[#4FE3CB] text-[#111827] dark:from-[#14B8A6] dark:to-[#0D9488] dark:text-white forest:from-[#A7F3D0] forest:to-[#6EE7B7] forest:text-[#172033] dark:forest:from-[#10B981] dark:forest:to-[#059669] dark:forest:text-white";
const STAMP = "px-2 text-[clamp(12px,1.1vw,17px)] text-[#6B7280] dark:text-[#9CA3AF]";
const NOTE = "m-auto text-center font-semibold text-[#6B7280] dark:text-[#9CA3AF]";
const DATE_DIVIDER = "flex items-center gap-3 text-[clamp(12px,1.1vw,17px)] font-semibold text-[#6B7280] dark:text-[#9CA3AF]";
const DATE_LINE = "flex-1 h-px bg-[#6B7280]/30 dark:bg-[#9CA3AF]/30";

function getPictureURL(person, name) {
    let forest = document.documentElement.dataset.scheme === "forest";
    let url = person && (person.pfp || person.profile_picture || person.profilePicture);

    if (url) {
        return url;
    }

    let initials = name
        .split(" ")
        .filter(Boolean)
        .map(function(word) { return word[0]; })
        .slice(0, 2)
        .join("")
        .toUpperCase()
        .replace(/&/g, "&amp;")
        .replace(/</g, "&lt;")
        .replace(/>/g, "&gt;");

    let svg =
        "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 100 100'>" +
        "<rect width='100' height='100' fill='" + (forest ? "#6EE7B7" : "#5EEAD4") + "'/>" +
        "<text x='50' y='50' dy='.35em' text-anchor='middle' font-family='sans-serif' " +
        "font-size='38' font-weight='700' fill='" + (forest ? "#101C19" : "#111827") + "'>" + initials + "</text></svg>";

    return "data:image/svg+xml;utf8," + encodeURIComponent(svg);
}

function formatWhen(value) {
    let date = new Date(value);

    if (isNaN(date)) {
        return String(value);
    }

    return date.toLocaleTimeString([], { hour: "numeric", minute: "2-digit" });
}

function showScreen(view) {
    document.getElementById("app").dataset.view = view;
}

// pictures made from initials remember their name, so they can be redrawn when the color scheme changes
function setPicture(img, person, name) {
    img.src = getPictureURL(person, name);

    if (person && (person.pfp || person.profile_picture || person.profilePicture)) {
        delete img.dataset.initials;
    } else {
        img.dataset.initials = name;
    }
}

function refreshInitialPictures() {
    document.querySelectorAll("img[data-initials]").forEach(function(img) {
        img.src = getPictureURL(null, img.dataset.initials);
    });
}

function makePicture(person, name, sizeClass) {
    let img = document.createElement("img");
    img.className = sizeClass;
    img.alt = "";
    setPicture(img, person, name);
    return img;
}

function personName(person) {
    if (!person) {
        return "";
    }

    let first = person.given_name || person.givenName || person.first_name || person.firstName || "";
    let last = person.surname || person.last_name || person.lastName || person.family_name || person.familyName || "";
    let full = (first + " " + last).trim();

    return full || person.name || person.full_name || person.fullName || person.display_name || person.displayName || person.username ||
        (typeof person.email === "string" ? person.email.split("@")[0] : "");
}

// only friends you already have messages with show in the list.
// typing in the search box searches ALL friends, so you can start a new chat.
function applyFriendFilter() {
    let friendsList = document.getElementById("friendsList");
    let search = document.getElementById("friendSearch").value.trim().toLowerCase();
    let shown = 0;

    friendsList.querySelectorAll("button").forEach(function(button) {
        let show;

        if (search) {
            show = button.dataset.name.includes(search);
        } else {
            show = button.dataset.started === "true" ||
                String(button.dataset.userid) === String(selectedFriendID);
        }

        button.style.display = show ? "" : "none";

        if (show) {
            shown++;
        }
    });

    let note = document.getElementById("friendsNote");

    if (!note && friendsList.querySelector("button")) {
        note = document.createElement("div");
        note.id = "friendsNote";
        note.className = "p-3.5";
        friendsList.appendChild(note);
    }

    if (note) {
        // no conversations yet: show nothing. only say something when a search finds nobody
        note.textContent = search ? "No friends found." : "";
        note.style.display = (shown === 0 && search) ? "" : "none";
    }
}

function showNote(text) {
    let inbox = document.getElementById("inbox");
    inbox.innerHTML = "";

    let note = document.createElement("div");
    note.className = NOTE;
    note.textContent = text;
    inbox.appendChild(note);
}

// date line shown above the first message of each day
function dayKey(value) {
    let date = new Date(value);
    return isNaN(date) ? null : date.toDateString();
}

function makeDateDivider(value) {
    let divider = document.createElement("div");
    divider.className = DATE_DIVIDER;
    divider.dataset.divider = "true";
    divider.setAttribute("role", "separator");

    let leftLine = document.createElement("div");
    leftLine.className = DATE_LINE;

    let label = document.createElement("span");
    label.textContent = new Date(value).toLocaleDateString([], { year: "numeric", month: "long", day: "numeric" });

    let rightLine = document.createElement("div");
    rightLine.className = DATE_LINE;

    divider.appendChild(leftLine);
    divider.appendChild(label);
    divider.appendChild(rightLine);
    return divider;
}

// messages you delete are remembered, so they stay gone after a reload.
// a message is identified by its id when the server sends one, otherwise by who/when/what.
let deletedCache = null;

function deletedStoreKey() {
    return "vibenest-deleted-" + (currentUserID === null ? "guest" : currentUserID);
}

function deletedSet() {
    let storeKey = deletedStoreKey();

    if (!deletedCache || deletedCache.storeKey !== storeKey) {
        let list = [];

        try {
            list = JSON.parse(localStorage.getItem(storeKey)) || [];
        } catch (error) {
            // nothing saved yet
        }

        deletedCache = { storeKey: storeKey, keys: new Set(list) };
    }

    return deletedCache.keys;
}

function messageKey(data) {
    let id = data.messageID !== undefined ? data.messageID : (data.message_id !== undefined ? data.message_id : data.id);

    if (id !== undefined && id !== null) {
        return "id:" + id;
    }

    let when = data.timestamp || data.created_at || data.sentAt || "";
    let time = new Date(when).getTime();

    return ["msg", data.senderID, data.receiverID, isNaN(time) ? String(when) : time, data.content || "", data.mediaURL || ""].join("|");
}

function rememberDeleted(key) {
    let keys = deletedSet();
    keys.add(key);

    try {
        localStorage.setItem(deletedStoreKey(), JSON.stringify(Array.from(keys)));
    } catch (error) {
        // storage can be unavailable, the message will only stay gone until the next reload
    }
}

function addMessage(data) {
    let key = messageKey(data);

    if (deletedSet().has(key)) {
        return;
    }

    let inbox = document.getElementById("inbox");
    let sentByMe = data.senderID === currentUserID;

    let friendName = document.getElementById("selectedFriend").textContent;
    let senderName = sentByMe ? personName(currentUser || {}) || "Me" : friendName;
    let senderPerson = sentByMe ? currentUser : allFriends.find(function(friend) {
        return String(friend.userID) === String(selectedFriendID);
    });

    let row = document.createElement("div");
    row.dataset.msgKey = key;
    row.className = MSG_ROW + (sentByMe ? MSG_ROW_SENT : "");

    let column = document.createElement("div");
    column.className = MSG_COL + (sentByMe ? MSG_COL_SENT : "");

    let bubble = document.createElement("div");
    bubble.className = BUBBLE + (sentByMe ? BUBBLE_SENT : BUBBLE_RECEIVED);
// Display message text
if (data.content) {
    let messageText = document.createElement("div");
    messageText.textContent = data.content;
    bubble.appendChild(messageText);
}

// Display an attached image
if (data.mediaURL) {
    let image = document.createElement("img");

    image.src = data.mediaURL;
    image.alt = "Shared image";
    image.loading = "lazy";
    image.addEventListener("load", function() {
        if (stickToBottom) {
            inbox.scrollTop = inbox.scrollHeight;
        }
    });

    image.style.maxWidth = "250px";
    image.style.maxHeight = "300px";
    image.style.width = "auto";
    image.style.height = "auto";
    image.style.borderRadius = "10px";
    image.style.marginTop = data.content ? "8px" : "0";

    bubble.appendChild(image);
}
    if (sentByMe) {
        row.classList.add("msg-row-sent");
        bubble.classList.add("my-bubble");
        bubble.title = "Click to delete";
        enableMessageDelete(bubble, row);
    }
    column.appendChild(bubble);

    let when = data.timestamp || data.created_at || data.sentAt;
    if (when) {
        let stamp = document.createElement("div");
        stamp.className = STAMP;
        stamp.textContent = formatWhen(when);
        column.appendChild(stamp);
    }

    row.appendChild(makePicture(senderPerson, senderName, AVATAR_SMALL));
    row.appendChild(column);

    let note = inbox.firstElementChild;
    if (note && note.className === NOTE) {
        inbox.innerHTML = "";
    }

    // this friend now has messages, so they stay in the list
    let activeButton = document.querySelector('#friendsList button[data-userid="' + selectedFriendID + '"]');

    if (activeButton) {
        activeButton.dataset.started = "true";
        setFriendPreview(activeButton, data.content || (data.mediaURL ? "Photo" : ""), when);
    }

    let day = when ? dayKey(when) : null;

    if (day) {
        row.dataset.day = day;

        let lastRow = inbox.lastElementChild;

        if (!lastRow || lastRow.dataset.day !== day) {
            inbox.appendChild(makeDateDivider(when));
        }
    }

    inbox.appendChild(row);
    stickToBottom = true;
    inbox.scrollTop = inbox.scrollHeight;
}

// getting data from the server
async function loadCurrentUser() {
    try {
        let response = await fetch("/api/current-user");

        if (!response.ok) {
            console.log("Please log in first.");
            return;
        }

        let user = await response.json();

        // some servers wrap the user, like { user: { ... } }
        if (user && user.user && typeof user.user === "object") {
            user = user.user;
        }

        currentUser = user;
        currentUserID = user.userID;

        console.log("Logged-in user:", currentUserID);
    } catch (error) {
        console.error("Could not load current user:", error);
    }
}

async function loadFriends() {
    let friendsList = document.getElementById("friendsList");

    try {
        let response = await fetch("/api/friends");

        friendsList.innerHTML = "";

        if (!response.ok) {
            console.log("Friends request returned", response.status);
            return;
        }

        let friends = await response.json();

        if (!Array.isArray(friends) || friends.length === 0) {
            return;
        }

        allFriends = friends;

        friends.forEach(function(friend) {
            let button = document.createElement("button");
            let friendName = personName(friend);

            button.type = "button";
            button.className = FRIEND_ROW;
            button.dataset.userid = friend.userID;
            button.dataset.name = friendName.toLowerCase();

            let details = document.createElement("div");
            details.className = "flex-1 min-w-0";

            let topLine = document.createElement("div");
            topLine.className = "flex items-center justify-between gap-2";
            topLine.dataset.top = "true";

            let name = document.createElement("div");
            name.className = FRIEND_NAME;
            name.textContent = friendName;
            topLine.appendChild(name);

            let lastTime = friend.last_message_time || friend.lastMessageTime;
            let lastMessage = friend.last_message || friend.lastMessage;
            let unread = friend.unread_count || friend.unreadCount || 0;

            button.dataset.started = (lastTime || lastMessage) ? "true" : "false";

            if (lastTime) {
                let time = document.createElement("span");
                time.className = FRIEND_TIME;
                time.dataset.time = "true";
                time.textContent = formatWhen(lastTime);
                topLine.appendChild(time);
            }

            details.appendChild(topLine);

            if (lastMessage || unread) {
                let bottomLine = document.createElement("div");
                bottomLine.className = "flex items-center justify-between gap-2";
                bottomLine.dataset.bottom = "true";

                let preview = document.createElement("span");
                preview.className = FRIEND_PREVIEW;
                preview.dataset.preview = "true";
                preview.textContent = lastMessage || "";
                bottomLine.appendChild(preview);

                if (unread) {
                    let badge = document.createElement("span");
                    badge.className = FRIEND_BADGE;
                    badge.dataset.unreadBadge = "true";
                    badge.textContent = unread;
                    bottomLine.appendChild(badge);
                }

                details.appendChild(bottomLine);
            }

            button.appendChild(makePicture(friend, friendName, AVATAR_BIG));
            button.appendChild(details);

            button.onclick = function() {
                selectFriend(friend.userID, friendName, friend);
            };

            friendsList.appendChild(button);
        });

        applyFriendFilter();

        // find out which friends you already have messages with (the friends route may not say)
        findConversations();

    } catch (error) {
        console.error("Error loading friends:", error);
        friendsList.textContent = "Could not load friends.";
    }
}

// sets the last-message line and time on a friend row, creating them if the row did not have any yet
function setFriendPreview(button, text, when) {
    let details = button.children[1];

    if (!details) {
        return;
    }

    if (when) {
        let time = details.querySelector("[data-time]");

        if (!time) {
            time = document.createElement("span");
            time.className = FRIEND_TIME;
            time.dataset.time = "true";
            details.querySelector("[data-top]").appendChild(time);
        }

        time.textContent = formatWhen(when);
    }

    let bottom = details.querySelector("[data-bottom]");

    if (!bottom) {
        bottom = document.createElement("div");
        bottom.className = "flex items-center justify-between gap-2";
        bottom.dataset.bottom = "true";
        details.appendChild(bottom);
    }

    let preview = bottom.querySelector("[data-preview]");

    if (!preview) {
        preview = document.createElement("span");
        preview.className = FRIEND_PREVIEW;
        preview.dataset.preview = "true";
        bottom.insertBefore(preview, bottom.firstChild);
    }

    preview.textContent = text;
}

// every friend is in the list, but only the ones you have messages with are shown.
// this asks the server for each friend's messages, marks the ones that have any, and puts the newest chats on top.
async function findConversations() {
    let friendsList = document.getElementById("friendsList");
    let buttons = Array.from(friendsList.querySelectorAll("button"));

    await Promise.all(buttons.map(async function(button) {
        try {
            let response = await fetch("/api/messages/" + button.dataset.userid);

            if (!response.ok) {
                return;
            }

            let messages = await response.json();

            if (Array.isArray(messages)) {
                messages = messages.filter(function(message) { return !deletedSet().has(messageKey(message)); });
            }

            if (!Array.isArray(messages) || messages.length === 0) {
                return;
            }

            let last = messages[messages.length - 1];
            let when = last.timestamp || last.created_at || last.sentAt;
            let time = new Date(when).getTime();

            button.dataset.started = "true";
            button.dataset.lastTime = isNaN(time) ? "0" : String(time);
            setFriendPreview(button, last.content || (last.mediaURL ? "Photo" : ""), when);
        } catch (error) {
            console.error("Could not check messages for friend " + button.dataset.userid + ":", error);
        }
    }));

    let started = buttons.filter(function(button) { return button.dataset.started === "true"; });
    let notStarted = buttons.filter(function(button) { return button.dataset.started !== "true"; });

    started.sort(function(a, b) {
        return Number(b.dataset.lastTime || 0) - Number(a.dataset.lastTime || 0);
    });

    let note = document.getElementById("friendsNote");

    started.concat(notStarted).forEach(function(button) {
        friendsList.insertBefore(button, note);
    });

    applyFriendFilter();
}

function highlightFriend(userID) {
    document.querySelectorAll("#friendsList button").forEach(function(button) {
        let isOpen = String(button.dataset.userid) === String(userID);

        FRIEND_ROW_ACTIVE.forEach(function(name) {
            button.classList.toggle(name, isOpen);
        });
    });
}

// opening a chat
async function selectFriend(userID, friendName, friend) {
    selectedFriendID = userID;

    document.getElementById("selectedFriend").textContent = friendName;
    setPicture(document.getElementById("selectedFriendPfp"), friend, friendName);

    showScreen("chat");

    highlightFriend(userID);
    applyFriendFilter();
    showNote("Loading messages...");

    try {
        let response = await fetch("/api/messages/" + userID);

        if (selectedFriendID !== userID) {
            return;
        }

        if (!response.ok) {
            showNote("Could not load messages.");
            return;
        }

        let messages = await response.json();

        if (selectedFriendID !== userID) {
            return;
        }

        document.querySelectorAll('#friendsList button[data-userid="' + userID + '"] [data-unread-badge]').forEach(function(badge) {
            badge.remove();
        });

        document.getElementById("inbox").innerHTML = "";

        if (messages.length === 0) {
            showNote("No messages yet.");
            return;
        }

        messages.forEach(addMessage);

        // every message here was deleted by you
        if (document.getElementById("inbox").children.length === 0) {
            showNote("No messages yet.");
        }

    } catch (error) {
        console.error("Could not load messages:", error);

        if (selectedFriendID === userID) {
            showNote("Could not load messages.");
        }
    }

    document.getElementById("messageInput").focus();
}

// websocket: live messages come in and go out through here
let socket = new WebSocket(
    (window.location.protocol === "https:" ? "wss://" : "ws://") +
    window.location.host + "/ws/messages"
);

socket.onopen = function() {
    console.log("Private messaging connected!");
};

socket.onclose = function() {
    console.log("Messaging disconnected.");
};

socket.onmessage = function(event) {
    let data;

    try {
        data = JSON.parse(event.data);
    } catch (error) {
        console.error("Invalid message:", event.data);
        return;
    }

    if (data.error) {
        alert(data.error);
        return;
    }

    if (currentUserID === null || selectedFriendID === null) {
        return;
    }

    let sentByMe =
        data.senderID === currentUserID &&
        data.receiverID === selectedFriendID;

    let receivedFromFriend =
        data.senderID === selectedFriendID &&
        data.receiverID === currentUserID;

    if (!sentByMe && !receivedFromFriend) {
        return;
    }

    addMessage(data);
};

function sendMessage() {
    let input = document.getElementById("messageInput");
    let message = input.value.trim();

    if (currentUserID === null) {
        alert("Please log in first.");
        return;
    }

    if (selectedFriendID === null) {
        alert("Please select a friend first.");
        return;
    }

    if (message === "") {
        return;
    }

    if (socket.readyState !== WebSocket.OPEN) {
        alert("Cannot connect to the server.");
        return;
    }

    let data = {
        receiverID: selectedFriendID,
        content: message
    };

    socket.send(JSON.stringify(data));
    input.value = "";
}

// buttons and inputs
document.getElementById("messageInput").addEventListener("keydown", function(event) {
    if (event.key === "Enter") {
        event.preventDefault();
        sendMessage();
    }
});

document.getElementById("backButton").addEventListener("click", function() {
    showScreen("list");
});

document.getElementById("friendSearch").addEventListener("input", applyFriendFilter);

// pencil button next to "Messages": opens the friend picker on desktop, jumps to the search box on touch devices
document.getElementById("newMessageButton").addEventListener("click", function() {
    if (window.matchMedia("(pointer: coarse)").matches) {
        document.getElementById("friendSearch").focus();
    } else {
        openNewChat();
    }
});

loadCurrentUser().then(loadFriends);
// will Open the image picker when the attachment button is clicked
const attachImageBtn = document.getElementById("attachImageBtn");
const messageImageInput = document.getElementById("messageImageInput");

if (attachImageBtn && messageImageInput) {
    attachImageBtn.addEventListener("click", () => {
        if (!selectedFriendID) {
            alert("Please select a friend first.");
            return;
        }

        messageImageInput.click();
    });
}
// will Upload the selected image
if (messageImageInput) {
    messageImageInput.addEventListener("change", async () => {
        const file = messageImageInput.files[0];

        if (!file || !selectedFriendID) {
            return;
        }

        // Check image type
        if (!["image/png", "image/jpeg"].includes(file.type)) {
            alert("Only PNG and JPEG images are allowed.");
            messageImageInput.value = "";
            return;
        }

        // Check image size
        if (file.size > 5 * 1024 * 1024) {
            alert("Image must be smaller than 5 MB.");
            messageImageInput.value = "";
            return;
        }

        const formData = new FormData();
        formData.append("receiverID", selectedFriendID);
        formData.append("media", file);

        try {
            const response = await fetch("/api/messages/upload", {
                method: "POST",
                body: formData
            });

            if (!response.ok) {
    alert("Could not send image.");
    return;
}

const uploadedMessage = await response.json();

// Display the uploaded image in the current conversation
if (selectedFriendID === Number(uploadedMessage.receiverID)) {
    addMessage(uploadedMessage);
}

        } catch (error) {
            console.error("Image upload error:", error);
            alert("Image upload failed.");
        } finally {
            messageImageInput.value = "";
        }
    });
}

/* Delete my own messages: right click on desktop, hold on phone. Removes it from this screen only. */
const messageMenu = document.getElementById("messageMenu");
const deleteMessageButton = document.getElementById("deleteMessageButton");
let messageToDelete = null;
let menuOpenedAt = 0;

function openMessageMenu(row, x, y) {
    messageToDelete = row;
    menuOpenedAt = Date.now();
    messageMenu.classList.remove("hidden");

    let left = Math.min(x, window.innerWidth - messageMenu.offsetWidth - 8);
    let top = Math.min(y, window.innerHeight - messageMenu.offsetHeight - 8);
    messageMenu.style.left = Math.max(8, left) + "px";
    messageMenu.style.top = Math.max(8, top) + "px";
}

function closeMessageMenu() {
    messageMenu.classList.add("hidden");
    messageToDelete = null;
}

function enableMessageDelete(bubble, row) {
    let holdTimer = null;
    let holdFired = false;
    let startX = 0;
    let startY = 0;

    function cancelHold() {
        clearTimeout(holdTimer);
        holdTimer = null;
    }

    bubble.style.webkitTouchCallout = "none";

    // desktop: right click
    bubble.addEventListener("contextmenu", function(event) {
        event.preventDefault();
        openMessageMenu(row, event.clientX, event.clientY);
    });

    // desktop: a normal click on your own message opens the same Delete menu (not while selecting text)
    bubble.addEventListener("click", function(event) {
        if (window.matchMedia("(pointer: coarse)").matches) {
            return;
        }

        if (window.getSelection().toString()) {
            return;
        }

        openMessageMenu(row, event.clientX, event.clientY);
    });

    // phone: hold for half a second
    bubble.addEventListener("touchstart", function(event) {
        let touch = event.touches[0];
        startX = touch.clientX;
        startY = touch.clientY;
        holdFired = false;

        holdTimer = setTimeout(function() {
            holdFired = true;
            openMessageMenu(row, startX, startY);
        }, 500);
    }, { passive: true });

    bubble.addEventListener("touchmove", function(event) {
        let touch = event.touches[0];

        if (Math.abs(touch.clientX - startX) > 10 || Math.abs(touch.clientY - startY) > 10) {
            cancelHold();
        }
    }, { passive: true });

    bubble.addEventListener("touchend", function(event) {
        cancelHold();

        if (holdFired) {
            event.preventDefault();
        }
    });

    bubble.addEventListener("touchcancel", cancelHold);
}

// "Delete" in the menu asks "are you sure?" first
const deleteConfirm = document.getElementById("deleteConfirm");
let pendingDelete = null;

function closeDeleteConfirm() {
    deleteConfirm.classList.add("hidden");
    deleteConfirm.classList.remove("flex");
    pendingDelete = null;
}

deleteMessageButton.addEventListener("click", function() {
    pendingDelete = messageToDelete;
    closeMessageMenu();

    if (pendingDelete) {
        deleteConfirm.classList.remove("hidden");
        deleteConfirm.classList.add("flex");
    }
});

document.getElementById("confirmDeleteButton").addEventListener("click", function() {
    if (pendingDelete) {
        if (pendingDelete.dataset.msgKey) {
            rememberDeleted(pendingDelete.dataset.msgKey);
        }

        // if this was the only message under a date line, remove that date line too
        let before = pendingDelete.previousElementSibling;
        let after = pendingDelete.nextElementSibling;

        if (before && before.dataset.divider && (!after || after.dataset.divider)) {
            before.remove();
        }

        pendingDelete.remove();

        let inbox = document.getElementById("inbox");

        if (inbox.children.length === 0) {
            showNote("No messages yet.");
        }
    }

    closeDeleteConfirm();
});

document.getElementById("cancelDeleteButton").addEventListener("click", closeDeleteConfirm);

deleteConfirm.addEventListener("click", function(event) {
    if (event.target === deleteConfirm) {
        closeDeleteConfirm();
    }
});

document.addEventListener("click", function(event) {
    if (Date.now() - menuOpenedAt < 400) {
        return;
    }

    if (!messageMenu.contains(event.target)) {
        closeMessageMenu();
    }
});

document.addEventListener("keydown", function(event) {
    if (event.key === "Escape") {
        closeMessageMenu();
        closeDeleteConfirm();
        closeNewChat();
        closeFriendsModal();
        closeSettingsModal();
    }
});

document.getElementById("inbox").addEventListener("scroll", closeMessageMenu);

// remembers if the chat is scrolled to the bottom, so late-loading images only push it down when it already is
document.getElementById("inbox").addEventListener("scroll", function() {
    let inbox = document.getElementById("inbox");
    stickToBottom = inbox.scrollHeight - inbox.scrollTop - inbox.clientHeight < 80;
});

/* New message: pick any friend to start a conversation with (desktop pencil button next to the Messages title) */
const newChat = document.getElementById("newChat");
const newChatSearch = document.getElementById("newChatSearch");
const newChatList = document.getElementById("newChatList");

function renderNewChatList() {
    let search = newChatSearch.value.trim().toLowerCase();
    let matches = allFriends.filter(function(friend) {
        return personName(friend).toLowerCase().includes(search);
    });

    newChatList.innerHTML = "";

    if (matches.length === 0) {
        let empty = document.createElement("div");
        empty.className = NOTE + " p-3.5";
        empty.textContent = "No friends found.";
        newChatList.appendChild(empty);
        return;
    }

    matches.forEach(function(friend) {
        let friendName = personName(friend);
        let button = document.createElement("button");

        button.type = "button";
        button.className = FRIEND_ROW;

        let name = document.createElement("div");
        name.className = FRIEND_NAME + " flex-1 min-w-0";
        name.textContent = friendName;

        button.appendChild(makePicture(friend, friendName, AVATAR_SMALL));
        button.appendChild(name);

        button.onclick = function() {
            closeNewChat();
            selectFriend(friend.userID, friendName, friend);
        };

        newChatList.appendChild(button);
    });
}

function openNewChat() {
    newChatSearch.value = "";
    renderNewChatList();
    newChat.classList.remove("hidden");
    newChat.classList.add("flex");
    newChatSearch.focus();
}

function closeNewChat() {
    newChat.classList.add("hidden");
    newChat.classList.remove("flex");
}

document.getElementById("closeNewChatButton").addEventListener("click", closeNewChat);
newChatSearch.addEventListener("input", renderNewChatList);

newChat.addEventListener("click", function(event) {
    if (event.target === newChat) {
        closeNewChat();
    }
});

/* Friends popup (Friends button in the nav bar) */
const friendsModal = document.getElementById("friendsModal");
const friendsModalSearch = document.getElementById("friendsModalSearch");
const friendsModalList = document.getElementById("friendsModalList");
const friendsTab = document.getElementById("friendsTab");
const requestsTab = document.getElementById("requestsTab");

const TAB_ACTIVE = ["bg-linear-to-br", "from-[#14B8A6]", "forest:from-[#10B981]", "to-[#0D9488]", "forest:to-[#059669]", "border-[#0D9488]", "forest:border-[#059669]", "text-white"];
const TAB_IDLE = ["bg-white/40", "border-[#0D9488]/30", "forest:border-[#059669]/30", "text-[#111827]", "forest:text-[#172033]", "dark:bg-white/5", "dark:text-[#F9FAFB]", "dark:forest:text-[#F0FDF4]"];
const MESSAGE_BUTTON =
    "shrink-0 rounded-xl border border-[#0D9488]/40 bg-[#5EEAD4]/30 px-4 py-2 text-sm font-semibold forest:border-[#059669]/40 forest:bg-[#6EE7B7]/30 " +
    "text-[#0B6F67] hover:bg-[#5EEAD4]/50 dark:text-[#9CF6E6] dark:bg-[#0D9488]/30 dark:hover:bg-[#0D9488]/50 cursor-pointer forest:text-[#047857] forest:hover:bg-[#6EE7B7]/50 dark:forest:text-[#A7F3D0] dark:forest:bg-[#059669]/30 dark:forest:hover:bg-[#059669]/50";
const AVATAR_MODAL = "shrink-0 size-[clamp(44px,3.6vw,60px)] rounded-full object-cover";

let friendsTabName = "friends";
// friend requests are not loaded yet, this will be filled in once there is a route for them
let friendRequests = [];

function setFriendsTab(name) {
    friendsTabName = name;

    [[friendsTab, "friends"], [requestsTab, "requests"]].forEach(function(pair) {
        let isActive = pair[1] === name;

        TAB_ACTIVE.forEach(function(c) { pair[0].classList.toggle(c, isActive); });
        TAB_IDLE.forEach(function(c) { pair[0].classList.toggle(c, !isActive); });
    });

    friendsModalSearch.placeholder = name === "friends" ? "Search for friends..." : "Search requests...";
    renderFriendsModal();
}

function renderFriendsModal() {
    let search = friendsModalSearch.value.trim().toLowerCase();
    let people = friendsTabName === "friends" ? allFriends : friendRequests;
    let matches = people.filter(function(person) {
        return personName(person).toLowerCase().includes(search);
    });

    document.getElementById("requestsCount").textContent = friendRequests.length ? " (" + friendRequests.length + ")" : "";
    friendsModalList.innerHTML = "";

    if (matches.length === 0) {
        let empty = document.createElement("div");
        empty.className = NOTE + " p-6";
        empty.textContent = friendsTabName === "friends" ? "No friends found." : "No friend requests right now.";
        friendsModalList.appendChild(empty);
        return;
    }

    matches.forEach(function(person, index) {
        let personLabel = personName(person);

        let row = document.createElement("div");
        row.className = "flex items-center gap-4 py-3" +
            (index < matches.length - 1 ? " border-b border-[#0D9488]/20 dark:border-[#374151] forest:border-[#059669]/20 dark:forest:border-[#2A4A3F]" : "");

        let name = document.createElement("div");
        name.className = "flex-1 min-w-0 truncate text-lg font-semibold";
        name.textContent = personLabel;

        row.appendChild(makePicture(person, personLabel, AVATAR_MODAL));
        row.appendChild(name);

        if (friendsTabName === "friends") {
            let messageButton = document.createElement("button");
            messageButton.type = "button";
            messageButton.className = MESSAGE_BUTTON;
            messageButton.textContent = "Message";

            messageButton.onclick = function() {
                closeFriendsModal();
                selectFriend(person.userID, personLabel, person);
            };

            row.appendChild(messageButton);
        }

        friendsModalList.appendChild(row);
    });
}

function openFriendsModal() {
    closeSettingsModal();
    closeNewChat();
    friendsModalSearch.value = "";
    setFriendsTab("friends");
    friendsModal.classList.remove("hidden");
    friendsModal.classList.add("flex");
}

function closeFriendsModal() {
    friendsModal.classList.add("hidden");
    friendsModal.classList.remove("flex");
}

document.getElementById("friendsNavButton").addEventListener("click", openFriendsModal);
document.getElementById("closeFriendsModal").addEventListener("click", closeFriendsModal);
friendsTab.addEventListener("click", function() { setFriendsTab("friends"); });
requestsTab.addEventListener("click", function() { setFriendsTab("requests"); });
friendsModalSearch.addEventListener("input", renderFriendsModal);

friendsModal.addEventListener("click", function(event) {
    if (event.target === friendsModal) {
        closeFriendsModal();
    }
});

/* Settings popup (Settings button in the nav bar) */
const settingsModal = document.getElementById("settingsModal");
const THEME_KEY = "vibenest-theme";
let theme = { scheme: "graphite", mode: "light" };

const CARD_SELECTED = ["border-[#14B8A6]", "forest:border-[#10B981]", "bg-[#5EEAD4]/15", "forest:bg-[#6EE7B7]/15"];
const MODE_ACTIVE = ["bg-linear-to-br", "from-[#14B8A6]", "forest:from-[#10B981]", "to-[#0D9488]", "forest:to-[#059669]", "border-[#0D9488]", "forest:border-[#059669]", "text-white"];

function updateSchemeCards() {
    settingsModal.querySelectorAll("[data-scheme-card]").forEach(function(card) {
        let isSelected = card.dataset.schemeCard === theme.scheme;

        "border-[#0D9488]/25 forest:border-[#059669]/25".split(" ").forEach(function(c) { card.classList.toggle(c, !isSelected); });
        CARD_SELECTED.forEach(function(c) { card.classList.toggle(c, isSelected); });

        let check = card.querySelector("[data-check]");
        check.classList.toggle("hidden", !isSelected);
        check.classList.toggle("grid", isSelected);

        card.querySelectorAll("[data-mode]").forEach(function(button) {
            let isActive = isSelected && button.dataset.mode === theme.mode;

            "bg-[#5EEAD4]/20 forest:bg-[#6EE7B7]/20".split(" ").forEach(function(c) { button.classList.toggle(c, !isActive); });
            MODE_ACTIVE.forEach(function(c) { button.classList.toggle(c, isActive); });
        });
    });
}

function applyTheme() {
    let root = document.documentElement;

    root.classList.toggle("dark", theme.mode === "dark");
    // the scheme name goes on <html>, the forest: classes and CSS read it
    root.dataset.scheme = theme.scheme;
    updateSchemeCards();

    // redraw the initials pictures in the new scheme's colors
    refreshInitialPictures();
}

function saveTheme() {
    try {
        localStorage.setItem(THEME_KEY, JSON.stringify(theme));
    } catch (error) {
        // storage can be unavailable, the theme just won't be remembered
    }
}

function loadTheme() {
    try {
        let saved = JSON.parse(localStorage.getItem(THEME_KEY));

        if (saved && (saved.scheme === "graphite" || saved.scheme === "forest") &&
            (saved.mode === "light" || saved.mode === "dark")) {
            theme = saved;
        }
    } catch (error) {
        // nothing saved yet
    }

    applyTheme();
}

function openSettingsModal() {
    closeFriendsModal();
    closeNewChat();
    settingsModal.classList.remove("hidden");
    settingsModal.classList.add("flex");
}

function closeSettingsModal() {
    settingsModal.classList.add("hidden");
    settingsModal.classList.remove("flex");
}

settingsModal.querySelectorAll("[data-scheme-card]").forEach(function(card) {
    card.addEventListener("click", function(event) {
        let modeButton = event.target.closest("[data-mode]");

        theme = {
            scheme: card.dataset.schemeCard,
            mode: modeButton ? modeButton.dataset.mode : theme.mode
        };

        applyTheme();
        saveTheme();
    });
});

document.getElementById("settingsNavButton").addEventListener("click", openSettingsModal);
document.getElementById("closeSettingsModal").addEventListener("click", closeSettingsModal);

// Log out: end the session on the server, forget the saved user id, and go to the login page
const LOGIN_URL = "/login"; // change this if your login page is at a different address

document.getElementById("logoutButton").addEventListener("click", async function() {
    try {
        // the server needs a logout route that clears the login session (ignored if it does not exist yet)
        await fetch("/user/logout", { method: "POST" });
    } catch (error) {
        // server unreachable, still log out on this device
    }

    try {
        localStorage.removeItem("loggedInUserId");
    } catch (error) {
        // storage can be unavailable
    }

    socket.close();
    window.location.href = LOGIN_URL;
});

settingsModal.addEventListener("click", function(event) {
    if (event.target === settingsModal) {
        closeSettingsModal();
    }
});

loadTheme();