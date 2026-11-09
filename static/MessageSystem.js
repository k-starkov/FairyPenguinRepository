
let selectedFriendID = null;
let currentUserID = null;
let chatRequestNumber = 0;
let loadedMessages = new Map();
let loadingHistory = false;
let deletingChat = false;

// Get logged-in user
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

// Load accepted friends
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
            let friendName =
                friend.given_name + " " + friend.surname;

            button.textContent = friendName;

            button.onclick = function() {
                selectFriend(friend.userID, friendName);
            };

            friendsList.appendChild(button);
            friendsList.appendChild(
                document.createElement("br")
            );
        });

    } catch (error) {
        console.error("Error loading friends:", error);
        friendsList.textContent = "Could not load friends.";
    }
}

// Display messages in order
function displayMessages() {
    let inbox = document.getElementById("inbox");
    inbox.innerHTML = "";

    let messages = Array.from(loadedMessages.values());

    messages.sort(function(a, b) {
        return a.messageID - b.messageID;
    });

    messages.forEach(function(data) {
        let message = document.createElement("p");

        if (data.senderID === currentUserID) {
            message.textContent = "You: " + data.content;
        } else {
            message.textContent = "Friend: " + data.content;
        }

        inbox.appendChild(message);
    });
}

// Select friend and load previous messages
async function selectFriend(userID, friendName) {
    if (deletingChat) {
        return;
    }

    selectedFriendID = userID;
    let requestNumber = ++chatRequestNumber;

    loadedMessages.clear();
    loadingHistory = true;

    document.getElementById("selectedFriend").textContent =
        friendName;

    document.getElementById("deleteChatButton").hidden = false;

    document.getElementById("inbox").textContent =
        "Loading messages...";

    try {
        let response = await fetch("/api/messages/" + userID);

        if (!response.ok) {
            throw new Error("Could not load chat history.");
        }

        let history = await response.json();

        if (requestNumber !== chatRequestNumber) {
            return;
        }

        history.forEach(function(data) {
            loadedMessages.set(data.messageID, data);
        });

        displayMessages();

    } catch (error) {
        if (requestNumber !== chatRequestNumber) {
            return;
        }

        console.error(error);

        document.getElementById("inbox").textContent =
            "Could not load messages.";

    } finally {
        if (requestNumber === chatRequestNumber) {
            loadingHistory = false;
        }
    }
}

// Delete chat for this user only
async function deleteChat() {
    if (selectedFriendID === null ||
        loadingHistory ||
        deletingChat) {
        return;
    }

    let confirmed = confirm(
        "Delete this chat for you only? " +
        "Your friend will still have their messages."
    );

    if (!confirmed) {
        return;
    }

    let friendID = selectedFriendID;
    let requestNumber = ++chatRequestNumber;

    deletingChat = true;
    loadingHistory = true;

    let button = document.getElementById("deleteChatButton");
    button.disabled = true;

    try {
        let response = await fetch(
            "/api/messages/" + friendID + "/delete",
            {
                method: "POST"
            }
        );

        if (!response.ok) {
            throw new Error("Could not delete chat.");
        }

        if (requestNumber !== chatRequestNumber) {
            return;
        }

        loadedMessages.clear();
        document.getElementById("inbox").innerHTML = "";

        // Reload messages sent after deletion
        let historyResponse = await fetch(
            "/api/messages/" + friendID
        );

        if (!historyResponse.ok) {
            throw new Error("Could not reload chat.");
        }

        let history = await historyResponse.json();

        if (requestNumber !== chatRequestNumber) {
            return;
        }

        history.forEach(function(data) {
            loadedMessages.set(data.messageID, data);
        });

        displayMessages();

    } catch (error) {
        console.error(error);
        alert("Could not delete chat. Please try again.");

    } finally {
        deletingChat = false;
        loadingHistory = false;
        button.disabled = false;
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

// Receive messages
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

    if (currentUserID === null ||
        selectedFriendID === null) {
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

    if (deletingChat) {
        return;
    }

    if (typeof data.messageID !== "number") {
        return;
    }

    loadedMessages.set(data.messageID, data);

    if (!loadingHistory) {
        displayMessages();
    }
};

// Send message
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

    if (loadingHistory || deletingChat) {
        alert("Please wait for the chat to load.");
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

loadCurrentUser();
loadFriends();
