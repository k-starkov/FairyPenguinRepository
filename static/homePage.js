/************************************************************
    ABSTRACT: homePage.js

    DESCRIPTION:

        This JavaScript file applies functionality to homePage.html.
        It loads user profile details, updates the user bio,
        handles logout, displays accepted friends, and shows
        pending friend requests from MySQL.

        It allows users to search for registered users,
        send friend requests, accept or decline requests,
        and remove existing friends from the Homepage.

*************************************************************
    RESPONSIBILITIES:
        ("DOMContentLoaded") - Loads the logged-in user's profile
                               and initializes homepage features.

        ("saveBioButton") - Updates the logged-in user's bio.

        ("logoutButton") - Logs the user out.

        ("loadHomepageFriends") - Displays accepted friends
                                  with Remove Friend buttons.

        ("loadPendingFriendRequests") - Displays incoming requests
                                        with Accept and Decline buttons.

        ("acceptHomepageFriendRequest") - Accepts friend requests.

        ("declineHomepageFriendRequest") - Declines friend requests.

        ("searchHomepageUsers") - Searches registered users by name
                                  using the /user/search API.

        ("sendHomepageFriendRequest") - Sends friend requests using
                                        /api/friends/request/<int>.

**************************************************************
REVISION HISTORY:

PROGRAMMER: Kristofer Starkov
8NOV2026:   Created initial homePage.js JavaScript file.
            Added saveBioButton and moved exitButton into this file.
            Renamed exitButton to logoutButton.

PROGRAMMER: Rishi Kathram
9NOV2026: Added friends list, search users, send requests,
          accept, decline, and remove friend features.

*************************************************************/





// Load user profile when homepage opens
document.addEventListener("DOMContentLoaded", async function() {

    let userID = localStorage.getItem("loggedInUserId");

    if (!userID) {
        alert("Please log in first!");
        window.location.href = "/";
        return;
    }

    try {
        let response = await fetch(`/user/profile/${userID}`);

        if (response.ok) {
            let user = await response.json();

            document.getElementById("loggedInUserName").innerText =
                user.display_name || "No Name";

            document.getElementById("loggedInUserBio").value =
                user.user_bio || "";

            if (user.profile_picture) {
                document.getElementById("loggedInUserProfilePic").src =
                    user.profile_picture;
            }
        }

    } catch (error) {
        console.error("Error loading user profile details:", error);
    }


    // Save user bio
    document.getElementById("saveBioButton").onclick = async function() {

        let updatedBio =
            document.getElementById("loggedInUserBio").value;

        try {
            let response = await fetch("/user/profile/update_bio", {
                method: "POST",
                headers: {
                    "Content-Type": "application/json"
                },
                body: JSON.stringify({
                    userID: parseInt(userID),
                    user_bio: updatedBio
                })
            });

            let statusMsg =
                document.getElementById("bioStatusMessage");

            if (response.ok) {
                statusMsg.style.color = "green";
                statusMsg.innerText = "Bio updated!";
                statusMsg.style.display = "inline";

                setTimeout(function() {
                    statusMsg.style.display = "none";
                }, 3000);

            } else {
                statusMsg.style.color = "red";
                statusMsg.innerText = "Error updating bio.";
                statusMsg.style.display = "inline";
            }

        } catch (error) {
            console.error("Error updating bio:", error);
        }
    };


    // Load accepted friends
    loadHomepageFriends();

    // Load pending friend requests
    loadPendingFriendRequests();


    // Search users button
    const friendSearchButton =
        document.getElementById("friendSearchButton");

    const friendSearchInput =
        document.getElementById("friendSearchInput");

    if (friendSearchButton && friendSearchInput) {

        friendSearchButton.onclick = function() {
            searchHomepageUsers();
        };

        // Allow searching by pressing Enter
        friendSearchInput.addEventListener("keydown", function(event) {
            if (event.key === "Enter") {
                event.preventDefault();
                searchHomepageUsers();
            }
        });
    }
});


// Logout button
document.getElementById("logoutButton").onclick = function() {

    localStorage.removeItem("loggedInUserId");

    window.location.href = "/";
};


// Load accepted friends from MySQL
async function loadHomepageFriends() {

    const friendsList = document.getElementById("friendsList");

    if (!friendsList) {
        return;
    }

    try {
        const response = await fetch("/api/friends", {
            credentials: "same-origin"
        });

        if (!response.ok) {
            friendsList.innerHTML =
                "<li>Could not load friends.</li>";
            return;
        }

        const friends = await response.json();

        friendsList.innerHTML = "";

        if (friends.length === 0) {
            friendsList.innerHTML =
                "<li>No friends yet.</li>";
            return;
        }

        friends.forEach(function(friend) {

            const item = document.createElement("li");

            const friendName = document.createElement("span");

            friendName.textContent =
                friend.display_name ||
                friend.given_name ||
                "Friend";

            // Remove Friend button
            const removeButton = document.createElement("button");

            removeButton.type = "button";
            removeButton.textContent = "Remove Friend";

            removeButton.onclick = async function() {

                const confirmRemove = confirm(
                    "Are you sure you want to remove this friend?"
                );

                if (!confirmRemove) {
                    return;
                }

                removeButton.disabled = true;

                try {
                    const response = await fetch(
                        `/api/friends/remove/${friend.userID}`,
                        {
                            method: "POST",
                            credentials: "same-origin"
                        }
                    );

                    if (response.ok) {
                        await loadHomepageFriends();
                    } else {
                        alert("Could not remove friend.");
                        removeButton.disabled = false;
                    }

                } catch (error) {
                    console.error("Error removing friend:", error);
                    alert("Something went wrong.");
                    removeButton.disabled = false;
                }
            };

            item.appendChild(friendName);
            item.appendChild(document.createTextNode(" "));
            item.appendChild(removeButton);

            friendsList.appendChild(item);
        });

    } catch (error) {

        console.error("Error loading homepage friends:", error);

        friendsList.innerHTML =
            "<li>Could not load friends.</li>";
    }
}


// Load incoming pending friend requests
async function loadPendingFriendRequests() {

    const requestsContainer =
        document.getElementById("pendingFriendRequests");

    if (!requestsContainer) {
        return;
    }

    requestsContainer.textContent = "Loading requests...";

    try {
        const response = await fetch("/api/friends/requests", {
            credentials: "same-origin"
        });

        if (!response.ok) {
            requestsContainer.textContent =
                "Could not load friend requests.";
            return;
        }

        const requests = await response.json();

        requestsContainer.innerHTML = "";

        if (requests.length === 0) {
            requestsContainer.textContent =
                "No pending requests.";
            return;
        }

        requests.forEach(function(request) {

            const requestItem = document.createElement("div");

            const senderName = document.createElement("span");

            senderName.textContent =
                request.given_name + " " + request.surname;

            // Accept button
            const acceptButton = document.createElement("button");

            acceptButton.type = "button";
            acceptButton.textContent = "Accept";

            // Decline button
            const declineButton = document.createElement("button");

            declineButton.type = "button";
            declineButton.textContent = "Decline";

            acceptButton.onclick = async function() {

                acceptButton.disabled = true;
                declineButton.disabled = true;

                await acceptHomepageFriendRequest(
                    request.senderID
                );
            };

            declineButton.onclick = async function() {

                acceptButton.disabled = true;
                declineButton.disabled = true;

                await declineHomepageFriendRequest(
                    request.senderID
                );
            };

            requestItem.appendChild(senderName);
            requestItem.appendChild(document.createTextNode(" "));
            requestItem.appendChild(acceptButton);
            requestItem.appendChild(document.createTextNode(" "));
            requestItem.appendChild(declineButton);

            requestsContainer.appendChild(requestItem);
        });

    } catch (error) {

        console.error("Error loading pending requests:", error);

        requestsContainer.textContent =
            "Could not load friend requests.";
    }
}


// Accept a pending friend request
async function acceptHomepageFriendRequest(senderID) {

    try {
        const response = await fetch(
            `/api/friends/accept/${senderID}`,
            {
                method: "POST",
                credentials: "same-origin"
            }
        );

        if (!response.ok) {
            alert("Could not accept friend request.");
            await loadPendingFriendRequests();
            return;
        }

        await loadPendingFriendRequests();
        await loadHomepageFriends();

    } catch (error) {

        console.error("Error accepting friend request:", error);

        alert("Something went wrong while accepting the request.");

        await loadPendingFriendRequests();
    }
}


// Decline a pending friend request
async function declineHomepageFriendRequest(senderID) {

    try {
        const response = await fetch(
            `/api/friends/decline/${senderID}`,
            {
                method: "POST",
                credentials: "same-origin"
            }
        );

        if (!response.ok) {
            alert("Could not decline friend request.");
            await loadPendingFriendRequests();
            return;
        }

        await loadPendingFriendRequests();

    } catch (error) {

        console.error("Error declining friend request:", error);

        alert("Something went wrong while declining the request.");

        await loadPendingFriendRequests();
    }
}


// Search registered users by name
async function searchHomepageUsers() {

    const searchInput =
        document.getElementById("friendSearchInput");

    const resultsContainer =
        document.getElementById("friendSearchResults");

    if (!searchInput || !resultsContainer) {
        return;
    }

    const searchText = searchInput.value.trim();

    if (searchText === "") {
        resultsContainer.textContent =
            "Please enter a name.";
        return;
    }

    if (searchText.length > 100) {
        resultsContainer.textContent =
            "Search name is too long.";
        return;
    }

    resultsContainer.textContent = "Searching...";

    try {
        const response = await fetch(
            `/user/search?q=${encodeURIComponent(searchText)}`,
            {
                credentials: "same-origin"
            }
        );

        if (!response.ok) {
            resultsContainer.textContent =
                "Could not search users.";
            return;
        }

        const users = await response.json();

        resultsContainer.innerHTML = "";

        const loggedInUserID = Number(
            localStorage.getItem("loggedInUserId")
        );

        // Do not display the logged-in user
        const filteredUsers = users.filter(function(user) {
            return Number(user.userID) !== loggedInUserID;
        });

        if (filteredUsers.length === 0) {
            resultsContainer.textContent =
                "No users found.";
            return;
        }

        filteredUsers.forEach(function(user) {

            const userItem = document.createElement("div");

            const userName = document.createElement("span");

            userName.textContent =
                user.display_name ||
                (user.given_name + " " + user.surname);

            const sendButton = document.createElement("button");

            sendButton.type = "button";
            sendButton.textContent = "Send Request";

            sendButton.onclick = async function() {

                sendButton.disabled = true;

                await sendHomepageFriendRequest(
                    user.userID,
                    sendButton
                );
            };

            userItem.appendChild(userName);
            userItem.appendChild(document.createTextNode(" "));
            userItem.appendChild(sendButton);

            resultsContainer.appendChild(userItem);
        });

    } catch (error) {

        console.error("Error searching users:", error);

        resultsContainer.textContent =
            "Something went wrong while searching.";
    }
}


// Send a friend request from search results
async function sendHomepageFriendRequest(receiverID, button) {

    try {
        const response = await fetch(
            `/api/friends/request/${receiverID}`,
            {
                method: "POST",
                credentials: "same-origin"
            }
        );

        if (response.ok) {

            button.textContent = "Request Sent";
            button.disabled = true;

        } else {

            const message = await response.text();

            if (response.status === 401) {
                alert("Please log in first.");
            } else {
                alert(
                    message ||
                    "Could not send friend request."
                );
            }

            button.disabled = false;
        }

    } catch (error) {

        console.error("Error sending friend request:", error);

        alert("Something went wrong while sending the request.");

        button.disabled = false;
    }
}