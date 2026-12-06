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

const AVATAR_SMALL = "shrink-0 size-[clamp(36px,3.6vw,54px)] rounded-full object-cover";
const FRIEND_NAME = "font-bold text-[clamp(16px,1.5vw,23px)] truncate";
const FRIEND_TIME = "friend-sub shrink-0 text-[clamp(12px,1.05vw,16px)] font-normal text-[#6B7280] dark:text-[#9CA3AF]";
const FRIEND_PREVIEW = "friend-sub truncate text-[clamp(13px,1.15vw,18px)] font-normal text-[#6B7280] dark:text-[#9CA3AF]";
const FRIEND_BADGE =
    "shrink-0 min-w-6 h-6 px-1.5 rounded-full grid place-items-center text-xs font-bold " +
    "bg-[#0D9488] text-white dark:bg-[#5EEAD4] dark:text-[#111827] forest:bg-[#059669] dark:forest:bg-[#6EE7B7] dark:forest:text-[#101C19]";

// thin ring around real profile pictures (initials pictures already draw their own circle), same colors as the initials
const PFP_RING = ["ring-[1.5px]", "ring-[#115E59]", "dark:ring-[#5EEAD4]", "forest:ring-[#047857]", "dark:forest:ring-[#6EE7B7]"];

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
const BUBBLE_DELETED =
    "px-3 py-2 text-sm italic font-normal " +
    "text-[#6B7280] dark:text-[#9CA3AF]";
const MSG_DOTS =
    "absolute -top-3 right-1 z-10 grid place-items-center size-7 rounded-lg border border-[#E5E7EB] bg-white text-lg font-bold leading-none text-[#374151] shadow-sm " +
    "hover:bg-[#F1F5F9] dark:bg-[#1F2937] dark:border-[#374151] dark:text-[#F9FAFB] dark:hover:bg-[#111827] cursor-pointer " +
    "forest:border-[#E6E2D6] forest:hover:bg-[#F1EFE8] dark:forest:bg-[#1C3029] dark:forest:border-[#2A4A3F] dark:forest:hover:bg-[#101C19] " +
    "desk:opacity-0 desk:group-hover:opacity-100 desk:focus-visible:opacity-100";
const STAMP = "px-2 text-[clamp(12px,1.1vw,17px)] text-[#6B7280] dark:text-[#9CA3AF]";
const NOTE = "m-auto text-center font-semibold text-[#6B7280] dark:text-[#9CA3AF]";
const DATE_DIVIDER = "flex items-center gap-3 text-[clamp(12px,1.1vw,17px)] font-semibold text-[#6B7280] dark:text-[#9CA3AF]";
const DATE_LINE = "flex-1 h-px bg-[#6B7280]/30 dark:bg-[#9CA3AF]/30";

// colors of the initials picture, same idea as the homepage (teal circle with teal letters), one per scheme and mode
function initialsColor() {
    let root = document.documentElement;
    let forest = root.dataset.scheme === "forest";
    let dark = root.classList.contains("dark");

    if (forest) {
        return dark ? "#6EE7B7" : "#047857";
    }

    return dark ? "#5EEAD4" : "#115E59";
}

function getPictureURL(person, name) {
    let url = person && (person.pfp || person.profile_picture || person.profilePicture);

    if (url) {
        // the server saves pictures as ./profile_pictures/..., the homepage serves them from /profile/pictures/...
        return url.replace("./profile_pictures/", "/profile/pictures/");
    }

    // no picture: first letters of the first and last name, like the homepage
    let initials = (name || "")
        .split(" ")
        .filter(Boolean)
        .map(function(word) { return word[0]; })
        .slice(0, 2)
        .join("")
        .toUpperCase()
        .replace(/&/g, "&amp;")
        .replace(/</g, "&lt;")
        .replace(/>/g, "&gt;") || "U";

    let color = initialsColor();

    let svg =
        "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 100 100'>" +
        "<circle cx='50' cy='50' r='49' fill='none' stroke='" + color + "' stroke-width='2'/>" +
        "<text x='50' y='50' dy='.35em' text-anchor='middle' font-family='sans-serif' " +
        "font-size='38' font-weight='700' fill='" + color + "'>" + initials + "</text></svg>";

    return "data:image/svg+xml;utf8," + encodeURIComponent(svg);
}

// the current-user and friends routes may not send the picture, so ask the profile route (the one the homepage uses)
async function addPicture(person) {
    if (!person || person.userID === undefined || "pfp" in person || "profile_picture" in person || "profilePicture" in person) {
        return;
    }

    try {
        let response = await fetch("/profile/" + person.userID);

        if (response.ok) {
            let profile = await response.json();
            person.profile_picture = profile.profile_picture || null;
        }
    } catch (error) {
        console.error("Could not load picture for " + person.userID + ":", error);
    }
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

    let hasPicture = !!(person && (person.pfp || person.profile_picture || person.profilePicture));

    if (hasPicture) {
        delete img.dataset.initials;
    } else {
        img.dataset.initials = name;
    }

    PFP_RING.forEach(function(name) { img.classList.toggle(name, hasPicture); });
}

function refreshInitialPictures() {
    document.querySelectorAll("img[data-initials]").forEach(function(img) {
        img.src = getPictureURL(null, img.dataset.initials);
    });
}

// avatar for the friends list and the friends popup, copied from the homepage (.list-avatar + createAvatar in homePage.js)
const LIST_AVATAR =
    "shrink-0 rounded-full overflow-hidden flex items-center justify-center font-bold leading-none select-none " +
    "bg-linear-135/srgb from-[#14B8A6] to-[#0D9488] text-white dark:from-[#5EEAD4] dark:to-[#14B8A6] dark:text-[#111827] " +
    "forest:from-[#10B981] forest:to-[#059669] dark:forest:from-[#6EE7B7] dark:forest:to-[#10B981] dark:forest:text-[#101C19]";

function makeListAvatar(person, name, sizeClass, fontClass) {
    let avatar = document.createElement("span");
    avatar.className = LIST_AVATAR + " " + sizeClass + " " + fontClass;

    let initials = (name || "")
        .split(" ")
        .filter(Boolean)
        .map(function(word) { return word[0]; })
        .slice(0, 2)
        .join("")
        .toUpperCase();

    avatar.textContent = initials;

    let url = person && (person.pfp || person.profile_picture || person.profilePicture);

    if (url) {
        let img = document.createElement("img");
        img.alt = "";
        img.className = "w-full h-full object-cover block";
        img.src = url.replace("./profile_pictures/", "/profile/pictures/");
        img.onerror = function() {
            img.remove();
            avatar.textContent = initials;
        };
        avatar.textContent = "";
        avatar.appendChild(img);
    }

    return avatar;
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
    row.dataset.copyText = data.content || "";

    let column = document.createElement("div");
    column.className = MSG_COL + (sentByMe ? MSG_COL_SENT : "");

    let bubble = document.createElement("div");
    bubble.className = data.is_deleted
    ? BUBBLE_DELETED
    : BUBBLE + (sentByMe ? BUBBLE_SENT : BUBBLE_RECEIVED);
    bubble.dataset.messageBubble = "true";
// Display message text
if (data.content) {
    let messageText = document.createElement("div");
    messageText.textContent = data.is_deleted
    ? "⊘ Message was deleted"
    : data.content;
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
    if (sentByMe && !data.is_deleted) {
        row.classList.add("msg-row-sent");
        bubble.classList.add("my-bubble");
        bubble.title = "Right click for options";
        bubble.classList.add("min-w-0");
        enableMessageDelete(bubble, row);

        // three dots in the top right corner of your own message (shows on hover on desktop): same menu as right click
        let line = document.createElement("div");
        line.className = "group relative max-w-full";
        line.appendChild(bubble);
        line.appendChild(makeMessageDots(row));
        column.appendChild(line);
    } else {
        column.appendChild(bubble);
    }

    let when = data.timestamp || data.created_at || data.sentAt;

    // remembered on the row so the friends list can show the newest message that is left after a delete
    row.dataset.preview = data.content || (data.mediaURL ? "Photo" : "");
    row.dataset.when = when || "";

    if (when) {
        let stamp = document.createElement("div");
        stamp.className = STAMP;
        stamp.textContent = formatWhen(when);
        column.appendChild(stamp);
    }

    row.appendChild(makeListAvatar(senderPerson, senderName, "size-[clamp(36px,3.6vw,54px)]", "text-[clamp(15px,1.5vw,22.7px)]"));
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
    function updateDeletedMessage(data) {
    let key = messageKey(data);

    let row = document.querySelector(
        '#inbox [data-msg-key="' + key + '"]'
    );

    if (!row) {
        return;
    }

    let bubble = row.querySelector("[data-message-bubble]");

    if (!bubble) {
        return;
    }

    let newBubble = bubble.cloneNode(false);
    newBubble.className = BUBBLE_DELETED;
    newBubble.textContent = "⊘ Message was deleted";
    newBubble.removeAttribute("title");
    newBubble.classList.remove("my-bubble");

    if (data.senderID === currentUserID &&
        bubble.parentElement.classList.contains("group")) {
        bubble.parentElement.replaceWith(newBubble);
    } else {
        bubble.replaceWith(newBubble);
    }

    row.dataset.copyText = "";
    row.dataset.preview = "Message was deleted";

    refreshChatPreview();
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

        await addPicture(currentUser);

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

        await Promise.all(friends.map(addPicture));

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

            button.appendChild(makeListAvatar(friend, friendName, "size-[clamp(52px,4.8vw,80px)]", "text-[clamp(22px,2.02vw,33.6px)]"));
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
    document.getElementById("selectedFriendPfp").replaceChildren(
        makeListAvatar(friend, friendName, "size-[clamp(40px,3.8vw,56px)]", "text-[clamp(17px,1.6vw,23.5px)]"));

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

    if (data.is_deleted) {
    updateDeletedMessage(data);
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

loadCurrentUser().then(loadFriends).then(loadFriendRequests);
// new requests show up on their own, like on the homepage
setInterval(loadFriendRequests, 3000);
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
const copyMessageButton = document.getElementById("copyMessageButton");
let messageToDelete = null;
let menuOpenedAt = 0;
let menuDots = null;

function openMessageMenu(row, x, y) {
    closeMessageMenu();
    messageToDelete = row;
    menuOpenedAt = Date.now();
    messageMenu.classList.remove("hidden");

    // an image with no text has nothing to copy
    copyMessageButton.classList.toggle("hidden", !row.dataset.copyText);

    // keep the three dots showing while its menu is open
    menuDots = row.querySelector("[data-msg-dots]");

    if (menuDots) {
        menuDots.style.opacity = "1";
    }

    let left = Math.min(x, window.innerWidth - messageMenu.offsetWidth - 8);
    let top = Math.min(y, window.innerHeight - messageMenu.offsetHeight - 8);
    messageMenu.style.left = Math.max(8, left) + "px";
    messageMenu.style.top = Math.max(8, top) + "px";
}

function closeMessageMenu() {
    messageMenu.classList.add("hidden");
    messageToDelete = null;

    if (menuDots) {
        menuDots.style.opacity = "";
        menuDots = null;
    }
}

function makeMessageDots(row) {
    let dots = document.createElement("button");
    dots.type = "button";
    dots.className = MSG_DOTS;
    dots.dataset.msgDots = "true";
    dots.setAttribute("aria-label", "Message options");
    dots.textContent = "\u22EE";

    dots.addEventListener("click", function() {
        // clicking the dots of the message that already has its menu open closes it
        if (messageToDelete === row && !messageMenu.classList.contains("hidden")) {
            closeMessageMenu();
            return;
        }

        let box = dots.getBoundingClientRect();
        openMessageMenu(row, box.left, box.bottom + 4);
    });

    return dots;
}

function copyTextFallback(text) {
    let box = document.createElement("textarea");
    box.value = text;
    box.style.position = "fixed";
    box.style.opacity = "0";
    document.body.appendChild(box);
    box.select();

    try {
        document.execCommand("copy");
    } catch (error) {
        console.error("Could not copy:", error);
    }

    box.remove();
}

function copyText(text) {
    if (navigator.clipboard && navigator.clipboard.writeText) {
        navigator.clipboard.writeText(text).catch(function() { copyTextFallback(text); });
    } else {
        copyTextFallback(text);
    }
}

copyMessageButton.addEventListener("click", function() {
    let text = messageToDelete ? messageToDelete.dataset.copyText : "";

    closeMessageMenu();

    if (text) {
        copyText(text);
    }
});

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

// after a delete: the friends list shows the newest message that is left, and a chat with no messages left leaves the list
function refreshChatPreview() {
    let inbox = document.getElementById("inbox");
    let rows = inbox.querySelectorAll("[data-msg-key]");
    let button = document.querySelector('#friendsList button[data-userid="' + selectedFriendID + '"]');

    if (rows.length > 0) {
        if (button) {
            let last = rows[rows.length - 1];
            let time = new Date(last.dataset.when).getTime();

            button.dataset.lastTime = isNaN(time) ? "0" : String(time);
            setFriendPreview(button, last.dataset.preview, last.dataset.when);
        }

        return;
    }

    // no messages left: take the chat out of the list and go back to the empty screen
    if (button) {
        button.dataset.started = "false";
        button.dataset.lastTime = "0";

        let time = button.querySelector("[data-time]");
        let bottom = button.querySelector("[data-bottom]");

        if (time) {
            time.remove();
        }

        if (bottom) {
            bottom.remove();
        }
    }

    selectedFriendID = null;
    document.getElementById("selectedFriend").textContent = "";
    inbox.innerHTML = "";
    showScreen("list");
    highlightFriend(null);
    applyFriendFilter();
}

document.getElementById("confirmDeleteButton").addEventListener("click", async function() {
    if (pendingDelete) {
        let key = pendingDelete.dataset.msgKey;

        if (!key || !key.startsWith("id:")) {
            alert("Invalid message.");
            closeDeleteConfirm();
            return;
        }

        let messageID = key.substring(3);

        try {
            let response = await fetch(
                "/api/messages/delete-message/" + messageID,
                { method: "POST" }
            );

            if (!response.ok) {
                alert("Could not delete message.");
            }

        } catch (error) {
            console.error(error);
            alert("Could not delete message.");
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

        button.appendChild(makeListAvatar(friend, friendName, "size-[clamp(36px,3.6vw,54px)]", "text-[clamp(15px,1.5vw,22.7px)]"));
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
const friendsModalSearchResults = document.getElementById("friendsModalSearchResults");

const TAB_ACTIVE = ["bg-linear-to-br", "from-[#14B8A6]", "forest:from-[#10B981]", "to-[#0D9488]", "forest:to-[#059669]", "border-[#0D9488]", "forest:border-[#059669]", "text-white"];
const TAB_IDLE = ["bg-white/40", "border-[#0D9488]/30", "forest:border-[#059669]/30", "text-[#111827]", "forest:text-[#172033]", "dark:bg-white/5", "dark:text-[#F9FAFB]", "dark:forest:text-[#F0FDF4]"];
// row cards and small buttons copied from the homepage friends modal (same sizes and spacing)
const LIST_CARD =
    "flex items-center gap-[10px] mt-[10px] px-[12px] py-[8px] rounded-[12px] [overflow-wrap:anywhere] text-[#111827] dark:text-[#F9FAFB] forest:text-[#172033] dark:forest:text-[#F0FDF4] " +
    "bg-linear-to-r/srgb from-[#F1F5F9] to-[#D5F6F0] dark:from-[#111827] dark:to-[#10303A] forest:from-[#F1EFE8] forest:to-[#D7F5E4] dark:forest:from-[#101C19] dark:forest:to-[#17342B]";
const LIST_BTN_BASE = "shrink-0 rounded-full border px-[12px] py-[4px] text-[0.8rem] font-semibold cursor-pointer hover:brightness-110 disabled:opacity-60 disabled:cursor-default ";
const LIST_BTN = LIST_BTN_BASE +
    "text-[#111827] bg-[#5EEAD4]/30 border-[#0D9488] dark:text-[#F9FAFB] dark:bg-[#0D9488]/30 dark:border-[#5EEAD4] " +
    "forest:text-[#172033] forest:bg-[#6EE7B7]/30 forest:border-[#059669] dark:forest:text-[#F0FDF4] dark:forest:bg-[#059669]/30 dark:forest:border-[#6EE7B7]";
const LIST_BTN_PRIMARY = LIST_BTN_BASE +
    "text-white bg-linear-to-br from-[#14B8A6] to-[#0D9488] border-[#0D9488] dark:text-[#111827] dark:from-[#5EEAD4] dark:to-[#14B8A6] dark:border-[#5EEAD4] " +
    "forest:from-[#10B981] forest:to-[#059669] forest:border-[#059669] dark:forest:text-[#101C19] dark:forest:from-[#6EE7B7] dark:forest:to-[#10B981] dark:forest:border-[#6EE7B7]";
const LIST_BTN_DANGER = LIST_BTN_BASE + "text-[#DC2626] bg-red-500/10 border-red-500/60 hover:bg-red-500/20 dark:text-[#F87171]";

let friendsTabName = "friends";
// the friend whose "Remove?" question is showing in the popup (null = none)
let confirmRemoveID = null;
// incoming friend requests (loaded from /friends/requests, the same route the homepage uses)
let friendRequests = [];

function setFriendsTab(name) {
    friendsTabName = name;
    confirmRemoveID = null;

    [[friendsTab, "friends"], [requestsTab, "requests"]].forEach(function(pair) {
        let isActive = pair[1] === name;

        TAB_ACTIVE.forEach(function(c) { pair[0].classList.toggle(c, isActive); });
        TAB_IDLE.forEach(function(c) { pair[0].classList.toggle(c, !isActive); });
    });

    // the search bar is only for the friends list, requests have none
    document.getElementById("friendsModalSearchArea").classList.toggle("hidden", name !== "friends");
    hideFriendSearchResults();

    renderFriendsModal();
}

function renderFriendsModal() {
    let matches = friendsTabName === "friends" ? allFriends : friendRequests;

    document.getElementById("requestsCount").textContent = "(" + friendRequests.length + ")";
    friendsModalList.innerHTML = "";

    if (matches.length === 0) {
        let empty = document.createElement("div");
        empty.className = NOTE + " p-6";
        empty.textContent = friendsTabName === "friends" ? "No friends yet." : "No friend requests right now.";
        friendsModalList.appendChild(empty);
        return;
    }

    matches.forEach(function(person, index) {
        let personLabel = personName(person);

        let row = document.createElement("div");
        row.className = LIST_CARD;

        let name = document.createElement("div");
        name.className = "flex-1 min-w-0 truncate text-left font-semibold";
        name.textContent = personLabel;

        row.appendChild(makeListAvatar(person, personLabel, "size-[38px]", "text-[0.85rem]"));
        row.appendChild(name);

        if (friendsTabName === "friends" && String(confirmRemoveID) === String(person.userID)) {
            // "Remove?" question for this friend
            let cancelButton = document.createElement("button");
            cancelButton.type = "button";
            cancelButton.className = LIST_BTN;
            cancelButton.textContent = "Cancel";

            let confirmButton = document.createElement("button");
            confirmButton.type = "button";
            confirmButton.className = LIST_BTN_DANGER;
            confirmButton.textContent = "Remove";

            cancelButton.onclick = function() {
                confirmRemoveID = null;
                renderFriendsModal();
            };

            confirmButton.onclick = function() {
                cancelButton.disabled = true;
                confirmButton.disabled = true;
                removeFriend(person);
            };

            name.textContent = "Remove " + personLabel + "?";
            row.appendChild(cancelButton);
            row.appendChild(confirmButton);
        } else if (friendsTabName === "friends") {
            let removeButton = document.createElement("button");
            removeButton.type = "button";
            removeButton.className = LIST_BTN_DANGER;
            removeButton.textContent = "Remove";

            // asks "Remove <name>?" right in the row first
            removeButton.onclick = function() {
                confirmRemoveID = person.userID;
                renderFriendsModal();
            };

            row.appendChild(removeButton);
        } else {
            let acceptButton = document.createElement("button");
            acceptButton.type = "button";
            acceptButton.className = LIST_BTN_PRIMARY;
            acceptButton.textContent = "Accept";

            let declineButton = document.createElement("button");
            declineButton.type = "button";
            declineButton.className = LIST_BTN_DANGER;
            declineButton.textContent = "Decline";

            acceptButton.onclick = function() {
                acceptButton.disabled = true;
                declineButton.disabled = true;
                respondToFriendRequest("accept", person.senderID);
            };

            declineButton.onclick = function() {
                acceptButton.disabled = true;
                declineButton.disabled = true;
                respondToFriendRequest("decline", person.senderID);
            };

            row.appendChild(acceptButton);
            row.appendChild(declineButton);
        }

        friendsModalList.appendChild(row);
    });
}

/* Search ALL users (not only friends) and send friend requests, same as the homepage:
   type a name in the search bar and press Enter. Each result shows its friendship status. */
const SEARCH_BUTTON = LIST_BTN;
const SEARCH_ROW = LIST_CARD;
const SEARCH_NOTE = "mt-[10px] text-[0.8rem] font-semibold text-[#6B7280] dark:text-[#9CA3AF]";
let friendSearchCount = 0;

function hideFriendSearchResults() {
    friendSearchCount++;
    friendsModalSearchResults.classList.add("hidden");
    friendsModalSearchResults.innerHTML = "";
}

function showFriendSearchNote(text) {
    let note = document.createElement("div");
    note.className = SEARCH_NOTE;
    note.textContent = text;

    friendsModalSearchResults.innerHTML = "";
    friendsModalSearchResults.classList.remove("hidden");
    friendsModalSearchResults.appendChild(note);
}

// one row of the results: picture, name, and a button that depends on the friendship status
function makeSearchRow(user) {
    let label = personName(user);

    let row = document.createElement("div");
    row.className = SEARCH_ROW;

    let name = document.createElement("div");
    name.className = "flex-1 min-w-0 truncate text-left font-semibold";
    name.textContent = label;

    let button = document.createElement("button");
    button.type = "button";
    button.className = SEARCH_BUTTON;

    let status = user.friendshipStatus || "none";

    if (status === "friends") {
        button.textContent = "Friends";
        button.disabled = true;
    } else if (status === "pending") {
        button.textContent = "Pending";
        button.disabled = true;
    } else if (status === "received") {
        button.textContent = "Accept Request";

        button.onclick = async function() {
            button.disabled = true;

            try {
                let result = await fetch("/friends/accept/" + user.userID, { method: "POST" });

                if (result.ok) {
                    button.textContent = "Friends";

                    await loadFriendRequests();
                    await loadFriends();

                    if (selectedFriendID !== null) {
                        highlightFriend(selectedFriendID);
                    }

                    renderFriendsModal();
                } else {
                    button.disabled = false;
                    alert("Could not accept friend request.");
                }
            } catch (error) {
                console.error("Accept request error:", error);
                button.disabled = false;
                alert("Something went wrong.");
            }
        };
    } else {
        button.textContent = "Add Friend";

        button.onclick = async function() {
            button.disabled = true;

            try {
                let result = await fetch("/friends/request/" + user.userID, { method: "POST" });

                if (result.ok) {
                    button.textContent = "Pending";
                } else {
                    button.disabled = false;
                    alert("Could not send friend request.");
                }
            } catch (error) {
                console.error("Friend request error:", error);
                button.disabled = false;
                alert("Something went wrong.");
            }
        };
    }

    row.appendChild(makeListAvatar(user, label, "size-[38px]", "text-[0.85rem]"));
    row.appendChild(name);
    row.appendChild(button);
    return row;
}

async function searchFriendsModal() {
    let name = friendsModalSearch.value.trim();

    if (name === "") {
        alert("Please enter a name.");
        return;
    }

    let thisSearch = ++friendSearchCount;

    showFriendSearchNote("Searching...");

    try {
        let response = await fetch("/profile/search?name=" + encodeURIComponent(name));

        if (!response.ok) {
            if (thisSearch === friendSearchCount) {
                showFriendSearchNote("Search failed.");
            }

            return;
        }

        let users = await response.json();

        // do not show your own account
        users = users.filter(function(user) {
            return String(user.userID) !== String(currentUserID);
        });

        await Promise.all(users.map(addPicture));

        // a newer search (or closing the popup / switching tabs) replaced this one
        if (thisSearch !== friendSearchCount) {
            return;
        }

        if (users.length === 0) {
            showFriendSearchNote("No users found.");
            return;
        }

        let count = document.createElement("div");
        count.className = SEARCH_NOTE;
        count.textContent = users.length === 1 ? "1 result found" : users.length + " results found";

        friendsModalSearchResults.innerHTML = "";
        friendsModalSearchResults.appendChild(count);
        users.forEach(function(user) {
            friendsModalSearchResults.appendChild(makeSearchRow(user));
        });
    } catch (error) {
        console.error("Search error:", error);

        if (thisSearch === friendSearchCount) {
            showFriendSearchNote("Search failed.");
        }
    }
}

// clicking anywhere outside the search bar and its results hides the results
document.addEventListener("click", function(event) {
    if (!event.target.closest("#friendsModalSearchArea")) {
        friendsModalSearchResults.classList.add("hidden");
    }
});

// removes a friend (same route the homepage uses), then refreshes the lists
async function removeFriend(person) {
    try {
        let response = await fetch("/friends/remove/" + person.userID, { method: "POST" });

        if (!response.ok) {
            alert("Could not remove friend.");
        } else {
            allFriends = allFriends.filter(function(friend) {
                return String(friend.userID) !== String(person.userID);
            });

            // the chat with this friend was open: go back to the empty state
            if (String(selectedFriendID) === String(person.userID)) {
                selectedFriendID = null;
                document.getElementById("selectedFriend").textContent = "";
                document.getElementById("inbox").innerHTML = "";
                showScreen("list");
            }

            await loadFriends();

            if (selectedFriendID !== null) {
                highlightFriend(selectedFriendID);
            }
        }
    } catch (error) {
        console.error("Error removing friend:", error);
        alert("Something went wrong.");
    }

    confirmRemoveID = null;
    renderFriendsModal();
}

// loads incoming requests; only redraws when something changed, so the list does not flicker while it refreshes
async function loadFriendRequests() {
    try {
        let response = await fetch("/friends/requests");

        if (!response.ok) {
            return;
        }

        let requests = await response.json();

        if (!Array.isArray(requests) || JSON.stringify(requests) === JSON.stringify(friendRequests)) {
            return;
        }

        friendRequests = requests;
        renderFriendsModal();
    } catch (error) {
        console.error("Error loading friend requests:", error);
    }
}

// accept or decline a request, then refresh the requests, the friends list and the chat list
async function respondToFriendRequest(action, senderID) {
    try {
        let response = await fetch("/friends/" + action + "/" + senderID, { method: "POST" });

        if (!response.ok) {
            alert("Could not " + action + " friend request.");
            renderFriendsModal();
            return;
        }

        await loadFriendRequests();
        await loadFriends();

        if (selectedFriendID !== null) {
            highlightFriend(selectedFriendID);
        }

        renderFriendsModal();
    } catch (error) {
        console.error("Friend request error:", error);
        alert("Something went wrong.");
        renderFriendsModal();
    }
}

function openFriendsModal() {
    loadFriendRequests();
    closeSettingsModal();
    closeNewChat();
    friendsModalSearch.value = "";
    setFriendsTab("friends");
    friendsModal.classList.remove("hidden");
    friendsModal.classList.add("flex");
}

function closeFriendsModal() {
    confirmRemoveID = null;
    friendsModal.classList.add("hidden");
    friendsModal.classList.remove("flex");
}

document.getElementById("friendsNavButton").addEventListener("click", openFriendsModal);
document.getElementById("closeFriendsModal").addEventListener("click", closeFriendsModal);
friendsTab.addEventListener("click", function() { setFriendsTab("friends"); });
requestsTab.addEventListener("click", function() { setFriendsTab("requests"); });
friendsModalSearch.addEventListener("focus", function() {
    if (friendsModalSearchResults.children.length > 0) {
        friendsModalSearchResults.classList.remove("hidden");
    }
});

friendsModalSearch.addEventListener("keydown", function(event) {
    if (event.key === "Enter") {
        event.preventDefault();
        searchFriendsModal();
    }
});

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