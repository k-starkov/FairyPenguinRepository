
let selectedFriendID = null;
let currentUserID = null;

// Get the logged-in user's ID
async function loadCurrentUser() {
    try {
        let response = await fetch("/api/current-user");

        if (!response.ok) {
            console.log("Please log in first.");
            return;
        }

        let user = await response.json();
        currentUserID = user.userID;

        console.log("Logged-in user:", currentUserID);
    } catch (error) {
        console.error("Could not load current user:", error);
    }
}

// Load accepted friends from MySQL
async function loadFriends() {
    let friendsList = document.getElementById("friendsList");

    try {
        let response = await fetch("/api/friends");

        if (!response.ok) {
            friendsList.textContent = "Could not load friends.";
            return;
        }

        let friends = await response.json();
        friendsList.innerHTML = "";

        if (friends.length === 0) {
            friendsList.textContent = "No friends added yet.";
            return;
        }

        friends.forEach(function(friend) {
            let button = document.createElement("button");
            let friendName = friend.given_name + " " + friend.surname;

            button.textContent = friendName;

            button.onclick = function() {
                selectFriend(friend.userID, friendName);
            };

            friendsList.appendChild(button);
            friendsList.appendChild(document.createElement("br"));
        });

    } catch (error) {
        console.error("Error loading friends:", error);
        friendsList.textContent = "Could not load friends.";
    }
}


// Select a friend and load previous messages
async function selectFriend(userID, friendName) {
    selectedFriendID = userID;

    document.getElementById("selectedFriend").textContent = friendName;

    let inbox = document.getElementById("inbox");
    inbox.textContent = "Loading messages...";

    try {
        let response = await fetch("/api/messages/" + userID);

        if (selectedFriendID !== userID) {
            return;
        }

        if (!response.ok) {
            inbox.textContent = "Could not load messages.";
            return;
        }

        let messages = await response.json();

        if (selectedFriendID !== userID) {
            return;
        }

        inbox.innerHTML = "";

        if (messages.length === 0) {
            inbox.textContent = "No messages yet.";
            return;
        }

        messages.forEach(function(data) {
            let message = document.createElement("p");

            if (data.senderID === currentUserID) {
                message.textContent = "You: " + data.content;
            } else {
                message.textContent = "Friend: " + data.content;
            }

            inbox.appendChild(message);
        });

    } catch (error) {
        console.error("Could not load messages:", error);

        if (selectedFriendID === userID) {
            inbox.textContent = "Could not load messages.";
        }
    }
}


// Connect to WebSocket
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

// Receive a private message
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

    // Check that this message belongs to the selected chat
    let sentByMe =
        data.senderID === currentUserID &&
        data.receiverID === selectedFriendID;

    let receivedFromFriend =
        data.senderID === selectedFriendID &&
        data.receiverID === currentUserID;

    if (!sentByMe && !receivedFromFriend) {
        return;
    }

    let inbox = document.getElementById("inbox");
    let message = document.createElement("p");

    if (sentByMe) {
        message.textContent = "You: " + data.content;
    } else {
        message.textContent = "Friend: " + data.content;
    }

    inbox.appendChild(message);
};

// Send a private message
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
        alert("Please enter a message.");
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

// Load user and friends when page opens
loadCurrentUser();
loadFriends();
