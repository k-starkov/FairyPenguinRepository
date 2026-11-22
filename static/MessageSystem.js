let selectedFriendID = null;
let currentUserID = null;
let currentUser = null;

// tailwind classes for the friends list and the message bubbles
const FRIEND_ROW =
    "flex items-center gap-[clamp(10px,1.1vw,16px)] w-full p-[clamp(8px,1vw,14px)] " +
    "rounded-[clamp(14px,1.6vw,22px)] text-left font-normal text-[#111827] dark:text-[#F9FAFB] " +
    "hover:bg-[#5EEAD4]/30 dark:hover:bg-[#0D9488]/30 transition-colors cursor-pointer";

const FRIEND_ROW_ACTIVE = [
    "bg-linear-to-r", "from-[#5EEAD4]/70", "to-[#5EEAD4]/35",
    "dark:from-[#0D9488]", "dark:to-[#0D9488]/60"
];

const AVATAR_BIG = "shrink-0 size-[clamp(52px,4.8vw,80px)] rounded-full object-cover";
const AVATAR_SMALL = "shrink-0 size-[clamp(36px,3.6vw,54px)] rounded-full object-cover";
const FRIEND_NAME = "font-bold text-[clamp(16px,1.5vw,23px)] truncate";
const FRIEND_TIME = "shrink-0 text-[clamp(12px,1.05vw,16px)] font-normal text-[#6B7280] dark:text-[#9CA3AF]";
const FRIEND_PREVIEW = "truncate text-[clamp(13px,1.15vw,18px)] font-normal text-[#6B7280] dark:text-[#9CA3AF]";
const FRIEND_BADGE =
    "shrink-0 min-w-6 h-6 px-1.5 rounded-full grid place-items-center text-xs font-bold " +
    "bg-[#0D9488] text-white dark:bg-[#5EEAD4] dark:text-[#111827]";

const MSG_ROW = "flex items-start gap-[clamp(10px,1vw,16px)]";
const MSG_ROW_SENT = " flex-row-reverse";
const MSG_COL = "flex flex-col gap-1.5 max-w-[min(82%,640px)]";
const MSG_COL_SENT = " items-end";
const BUBBLE =
    "px-[clamp(16px,1.8vw,28px)] py-[clamp(10px,1.1vw,16px)] rounded-3xl " +
    "text-[clamp(15px,1.5vw,23px)] font-semibold break-words bg-linear-to-br ";
const BUBBLE_RECEIVED =
    "from-[#EEF2F8] to-[#DFE7F3] text-[#111827] dark:from-white/10 dark:to-white/5 dark:text-[#F9FAFB]";
const BUBBLE_SENT =
    "from-[#7FF3DF] to-[#4FE3CB] text-[#111827] dark:from-[#14B8A6] dark:to-[#0D9488] dark:text-white";
const STAMP = "px-2 text-[clamp(12px,1.1vw,17px)] text-[#6B7280] dark:text-[#9CA3AF]";
const NOTE = "m-auto text-center font-semibold text-[#6B7280] dark:text-[#9CA3AF]";

function getPictureURL(person, name) {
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
        .toUpperCase();

    let svg =
        "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 100 100'>" +
        "<rect width='100' height='100' fill='#5EEAD4'/>" +
        "<text x='50' y='50' dy='.35em' text-anchor='middle' font-family='sans-serif' " +
        "font-size='38' font-weight='700' fill='#111827'>" + initials + "</text></svg>";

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

function makePicture(person, name, sizeClass) {
    let img = document.createElement("img");
    img.className = sizeClass;
    img.alt = "";
    img.src = getPictureURL(person, name);
    return img;
}

function personName(person) {
    return ((person.given_name || "") + " " + (person.surname || "")).trim();
}

function showNote(text) {
    let inbox = document.getElementById("inbox");
    inbox.innerHTML = "";

    let note = document.createElement("div");
    note.className = NOTE;
    note.textContent = text;
    inbox.appendChild(note);
}

function addMessage(data) {
    let inbox = document.getElementById("inbox");
    let sentByMe = data.senderID === currentUserID;

    let friendName = document.getElementById("selectedFriend").textContent;
    let senderName = sentByMe ? personName(currentUser || {}) || "Me" : friendName;
    let senderPerson = sentByMe ? currentUser : null;

    let row = document.createElement("div");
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

    image.style.maxWidth = "250px";
    image.style.maxHeight = "300px";
    image.style.width = "auto";
    image.style.height = "auto";
    image.style.borderRadius = "10px";
    image.style.marginTop = data.content ? "8px" : "0";

    bubble.appendChild(image);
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

    inbox.appendChild(row);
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

            let name = document.createElement("div");
            name.className = FRIEND_NAME;
            name.textContent = friendName;
            topLine.appendChild(name);

            let lastTime = friend.last_message_time || friend.lastMessageTime;
            let lastMessage = friend.last_message || friend.lastMessage;
            let unread = friend.unread_count || friend.unreadCount || 0;

            if (lastTime) {
                let time = document.createElement("span");
                time.className = FRIEND_TIME;
                time.textContent = formatWhen(lastTime);
                topLine.appendChild(time);
            }

            details.appendChild(topLine);

            if (lastMessage || unread) {
                let bottomLine = document.createElement("div");
                bottomLine.className = "flex items-center justify-between gap-2";

                let preview = document.createElement("span");
                preview.className = FRIEND_PREVIEW;
                preview.textContent = lastMessage || "";
                bottomLine.appendChild(preview);

                if (unread) {
                    let badge = document.createElement("span");
                    badge.className = FRIEND_BADGE;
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

    } catch (error) {
        console.error("Error loading friends:", error);
        friendsList.textContent = "Could not load friends.";
    }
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
    document.getElementById("selectedFriendPfp").src = getPictureURL(friend, friendName);

    showScreen("chat");

    highlightFriend(userID);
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

        document.getElementById("inbox").innerHTML = "";

        if (messages.length === 0) {
            showNote("No messages yet.");
            return;
        }

        messages.forEach(addMessage);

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

document.getElementById("friendSearch").addEventListener("input", function(event) {
    let search = event.target.value.trim().toLowerCase();

    document.querySelectorAll("#friendsList button").forEach(function(button) {
        button.style.display = button.dataset.name.includes(search) ? "" : "none";
    });
});

document.getElementById("newMessageButton").addEventListener("click", function() {
    document.getElementById("friendSearch").focus();
});

loadCurrentUser();
loadFriends();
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

/* Three-dot menu and Delete Chat for Me */
const chatMenuButton = document.getElementById("chatMenuButton");
const chatMenuDropdown = document.getElementById("chatMenuDropdown");
const deleteChatButton = document.getElementById("deleteChatButton");


chatMenuButton.addEventListener("click", function(event) {
    event.stopPropagation();
    const isHidden = chatMenuDropdown.classList.toggle("hidden");
    chatMenuButton.setAttribute("aria-expanded", String(!isHidden));
});


document.addEventListener("click", function(event) {
    if (!chatMenuDropdown.contains(event.target) &&
        !chatMenuButton.contains(event.target)) {
        chatMenuDropdown.classList.add("hidden");
        chatMenuButton.setAttribute("aria-expanded", "false");
    }
});

// Delete conversation for the logged-in user
deleteChatButton.addEventListener("click", async function() {
    chatMenuDropdown.classList.add("hidden");
    chatMenuButton.setAttribute("aria-expanded", "false");

    if (selectedFriendID === null) {
        return;
    }

    const friendID = selectedFriendID;

    const confirmed = confirm(
        "Delete this chat for you? The other person will still have their messages."
    );

    if (!confirmed) {
        return;
    }

    try {
        const response = await fetch(
            "/api/messages/delete-chat/" + friendID,
            { method: "POST" }
        );

        if (!response.ok) {
            alert("Could not delete chat.");
            return;
        }

        // Clear only the conversation being deleted
        if (selectedFriendID === friendID) {
            document.getElementById("inbox").innerHTML = "";
        }

    } catch (error) {
        console.error("Delete chat error:", error);
        alert("Something went wrong.");
    }
});
