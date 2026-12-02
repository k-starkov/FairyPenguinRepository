/************************************************************
    ABSTRACT: homePage.js

    DESCRIPTION:

        This JavaScript file applies functionality to homePage.html

*************************************************************
    RESPONSIBILITIES:
        ("DOMContentLoaded")    - Checks the localStorage for a loggedInUserId passed from the login.
                                  If there is no userID, it redirects back to the LoginPage.html.
                                  It gets the /user/profile/<int> CROW_ROUTE to load the users profile details.

        ("saveBioButton")       - Adds functionality to the bio button. Targets the "loggedInUser" from localStorage
                                  redirects to the /user/profile/update_bio CROW_ROUTE to update and store user bio.

        ("logoutButton")        - When the logout button is clicked, it deletes the loggedInUserId from local storage,
                                  and redirects back to the LoginPage.html.

**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Kristofer Starkov
8NOV2026:   Created initial homePage.js JavaScript file
            Added saveBioButton and moved "exitButton" to this .js file.
            Renamed "exitButton" to "logoutButton" for a more intuitive UI,
            clearing up confusion between closing the app and logging out of an account.

9NOV2026:   Updated redirect to /login upon logout.
            Updated endpoints to reflect ProfileRoutes.hpp endpoints

PROGRAMMER: Mary Kemner
13NOV2026:  Added drag and drop functionality to the profile picture area.

PROGRAMMER: Rishi Kathram
15NOV2026:  Fixed Small Bugs.

PROGRAMMER: Mary Kemner
19NOV2026:  Loaded user bio in as read-only text for mobile view.
            Added elipsis menu wrapper in mobile view at top right 
            corner of profile details, allowing users to edit their profile.
            Loaded user profile picture in create new post area.

PROGRAMMER: Rishi Kathram
22NOV2026:  Updated user search results to display
            friendship status for each user.
            Added Add Friend, Pending, Accept Request,
            and Friends button states.
            Added automatic friendship updates every
            three seconds without refreshing the page.

PROGRAMMER: Mary Kemner
27NOV2026:  Loaded user profile picture in profile details.
            Fixed font size, color, and border of profile initials
            when user does not have a saved profile picture.
            Updates number of friend requests in requests button.

28NOV2026:  In friends modal, added functionality to friends and requests
            tab/buttons to show respectively.

29NOV2026:  Added functionality to open and close friends and create post
            modals when clicking on their respective buttons.

30NOV2026:  Set values of edit profile form to current user profile details
            such as their profile picture, first name, last name, and bio.
            Can upload a new profile picture using a file picker and save it to
            the database.
            Can edit profile information (first name, last name, bio) and save it
            to the database.
            Added functionality to open and close edit profile and settings modals
            when clicking on their respective buttons.

*************************************************************/
document.addEventListener("DOMContentLoaded", async function() {
    let userID = localStorage.getItem("loggedInUserId");

    if(!userID) {
        alert("Please log in first!");
        window.location.href = "/login";
        return;
    }

    try {
        let response = await fetch(`/profile/${userID}`)

        if (response.ok) {
            let user = await response.json();

            const fullName = document.getElementById("loggedInUserName");
            const firstInitial = (user.given_name || "U").charAt(0);
            const lastInitial = (user.surname || "").charAt(0);
            const initials = `${firstInitial}${lastInitial}`.toUpperCase();
            fullName.innerText = user.display_name || "No Name";
            document.getElementById("loggedInUserBio").value = user.user_bio || "";
            document.getElementById("bio").innerText = user.user_bio || "";

            const editFirstName = document.getElementById("editFirstName");
            const editLastName = document.getElementById("editLastName");
            const editBio = document.getElementById("editBio");
            if (editFirstName) editFirstName.value = user.given_name || "First Name";
            if (editLastName) editLastName.value = user.surname || "Last Name";
            if (editBio) editBio.value = user.user_bio || "";

            const avatar = document.getElementById("userPostPFP");
            avatar.className = "w-[3em] h-[3em] overflow-hidden shrink-0 flex items-center justify-center rounded-full text-teal-800"
            avatar.innerHTML = "";
            const userAvatar = document.getElementById("userPFP");
            userAvatar.className = "w-20 h-20 lg:h-30 lg:w-30 overflow-hidden shrink-0 flex items-center justify-center rounded-full text-teal-800";
            userAvatar.innerHTML = "";
            const setUserAvatar = document.getElementById("userAvatar");
            setUserAvatar.className = "w-15 h-15 lg:h-20 lg:w-20 overflow-hidden shrink-0 flex items-center justify-center rounded-full text-teal-800";
            setUserAvatar.innerHTML = "";

            if (user.profile_picture) {
                const pfp = document.getElementById("loggedInUserProfilePic");
                pfp.src = user.profile_picture.replace("./profile_pictures/", "/profile/pictures/");
                pfp.classList.remove("hidden");
                const img = document.createElement("img");
                img.src = user.profile_picture.replace("./profile_pictures/", "/profile/pictures/");
                img.alt = `${fullName}'s profile picture`;
                img.style.width = "100%";
                img.style.height = "100%";
                img.style.objectFit = "cover";
                img.style.display = "block";

                avatar.appendChild(img);

                const userImg = img.cloneNode();
                userAvatar.appendChild(userImg);

                const setUserImg = img.cloneNode();
                setUserAvatar.appendChild(setUserImg);
            } else {
                avatar.classList.add("border", "border-teal-800");
                const postInitials = document.createElement("span");
                postInitials.className = "text-xl font-bold leading-none select-none";
                postInitials.textContent = initials;
                avatar.appendChild(postInitials);

                userAvatar.classList.add("border", "border-teal-800");
                const profileInitials = document.createElement("span");
                profileInitials.className = "text-3xl lg:text-5xl font-bold leading-none select-none";
                profileInitials.textContent = initials;
                userAvatar.appendChild(profileInitials);

                setUserAvatar.classList.add("border", "border-teal-800");
                const setProfileInitials = document.createElement("span");
                setProfileInitials.className = "text-2xl lg:text-4xl font-bold leading-none select-none";
                setProfileInitials.textContent = initials;
                setUserAvatar.appendChild(setProfileInitials);
            }
        }
    } catch (error) {
        console.error("Error loading user profile details:", error);
    }

    let selectedFile = null;
    const changePfpButton = document.getElementById("changePfpButton");
    const profileImageInput = document.getElementById("profileImageInput");
    const setUserAvatar = document.getElementById("userAvatar");

    if (changePfpButton && profileImageInput) {
        changePfpButton.addEventListener("click", () => {
            profileImageInput.click();
        });

        profileImageInput.addEventListener("change", () => {
            const file = profileImageInput.files[0];
            if (!file) return;

            if (!file.type.startsWith("image/")) {
                alert("Please select an image file.");
                return;
            }

            selectedFile = file;

            const previewUrl = URL.createObjectURL(file);
            const setUserAvatar = document.getElementById("userAvatar");
            setUserAvatar.classList.remove("border", "border-teal-800");
            setUserAvatar.innerHTML = "";

            const previewImg = document.createElement("img");
            previewImg.src = previewUrl;
            previewImg.alt = "Selected profile picture";
            previewImg.style.width = "100%";
            previewImg.style.height = "100%";
            previewImg.style.objectFit = "cover";
            previewImg.style.display = "block";
            setUserAvatar.appendChild(previewImg);
        });
    }

    document.getElementById("saveProfileChangesButton").onclick = async function() {
        let updatedFirstName = document.getElementById("editFirstName").value.trim();
        let updatedLastName = document.getElementById("editLastName").value.trim();
        let updatedBio = document.getElementById("editBio").value.trim();

        try {
            const bioRes = await fetch('/profile/update_bio', {
                method: 'POST',
                headers: {
                    "Content-Type": "application/json"
                },
                body: JSON.stringify({
                    userID: parseInt(userID),
                    user_bio: updatedBio
                })
            });

            if (!bioRes.ok) {
                console.error("Bio failed:", bioRes.status, await bioRes.text());
                alert("Error saving profile changes.");
                return;
            }

            const nameRes = await fetch('/profile/update_user_name', {
                method: 'POST',
                headers: {
                    "Content-Type": "application/json"
                },
                body: JSON.stringify({
                    userID: parseInt(userID),
                    given_name: updatedFirstName,
                    surname: updatedLastName
                })
            });

            if (!nameRes.ok) {
                console.error("Name failed:", nameRes.status, await nameRes.text());
                alert("Error saving profile changes.");
                return;
            }

            if (selectedFile) {
                const formData = new FormData();
                formData.append("userID", userID);
                formData.append("profile_picture", selectedFile);

                const pfpRes = await fetch('/profile/upload_profile_pic', {
                    method: 'POST',
                    body: formData
                });

                if (!pfpRes.ok) {
                    console.error("PFP failed:", pfpRes.status, await pfpRes.text());
                    alert("Error saving profile changes.");
                    return;
                }
            }

            const fullNameEl = document.getElementById("loggedInUserName");
            if (fullNameEl && (updatedFirstName || updatedLastName)) {
                fullNameEl.innerText = `${updatedFirstName} ${updatedLastName}`.trim();
            }

            const bioEl = document.getElementById("bio");
            if (bioEl) bioEl.innerText = updatedBio;

            let newSrc = null;

            if (selectedFile) {
                newSrc = URL.createObjectURL(selectedFile);
                ["userPostPFP", "userPFP", "userAvatar"].forEach((id) => {
                    const container = document.getElementById(id);
                    if (container) {
                        container.classList.remove("border", "border-teal-800");
                        container.innerHTML = "";
                        const img = document.createElement("img");
                        img.src = newSrc;
                        img.alt = `${updatedFirstName}'s profile picture`;
                        img.style.width = "100%";
                        img.style.height = "100%";
                        img.style.objectFit = "cover";
                        img.style.display = "block";

                        container.appendChild(img);
                    }
                });
                selectedFile = null;
                if (profileImageInput) profileImageInput.value = "";
            }

            document.querySelectorAll(".newsPost").forEach((postEl) => {
                if (!postEl.querySelector(".postMenuWrapper")) return;

                if (fullNameEl && (updatedFirstName || updatedLastName)) {
                    const authorEl = postEl.querySelector(".postAuthorName");
                    if (authorEl) authorEl.textContent = fullNameEl.innerText;
                }

                if (newSrc) {
                    const postAvatar = postEl.querySelector(".postAvatar");
                    if (postAvatar) {
                        postAvatar.innerHTML = "";
                        const img = document.createElement("img");
                        img.src = newSrc;
                        img.alt = `${fullNameEl ? fullNameEl.innerText : "User"}'s profile picture`;
                        img.style.width = "100%";
                        img.style.height = "100%";
                        img.style.objectFit = "cover";
                        img.style.display = "block";
                        postAvatar.appendChild(img);
                    }
                }
            });

            document.getElementById("editProfileModal").close();
        } catch (error) {
            console.error("Fetch operation failed completely inside browser:", error);
        }
    };

    const menuBtn = document.querySelector(".profileMenuBtn");
    const dropdown = document.querySelector(".profileMenuDropdown");
    const editBtn = document.querySelector(".editProfileButton");

    menuBtn.addEventListener("click", (e) => {
        e.stopPropagation();
        document.querySelectorAll(".profileMenuDropdown").forEach(el => {
            if (el !== dropdown) el.classList.add("hidden");
        });
        dropdown.classList.toggle("hidden");
    });

    document.addEventListener("click", () => {
        document.querySelectorAll(".profileMenuDropdown").forEach(el => el.classList.add("hidden"));
    });
});

document.getElementById("logoutButton").onclick = async function() {
    try {
        const response = await fetch("/user/logout", {
            method: "POST"
        });

        if (response.ok) {
            localStorage.removeItem("loggedInUserId");
            window.location.href = "/login";
        } else {
            alert("Logout failed. Please try again.");
        }
    } catch (error) {
        console.error("Logout error:", error);
        alert("Could not log out. Please try again.");
    }
};

function updateRequestCount(count) {
    const friendRequestCount = document.getElementById("requestCount");
    if (friendRequestCount) {
        friendRequestCount.textContent = `(${count})`;
    }
}

document.addEventListener("DOMContentLoaded", () => {
    const friendsTabBtn = document.getElementById("friendsTabBtn");
    const requestsTabBtn = document.getElementById("requestsTabBtn");
    const friendsView = document.getElementById("friendsTab");
    const requestsView = document.getElementById("requestsTab");

    if (friendsTabBtn && requestsTabBtn) {
        // Switch to Friends view
        friendsTabBtn.addEventListener("click", () => {
            friendsTabBtn.setAttribute("aria-pressed", "true");
            requestsTabBtn.setAttribute("aria-pressed", "false");
            friendsView.classList.remove("hidden");
            requestsView.classList.add("hidden");
        });

        // Switch to Requests view
        requestsTabBtn.addEventListener("click", () => {
            requestsTabBtn.setAttribute("aria-pressed", "true");
            friendsTabBtn.setAttribute("aria-pressed", "false");
            requestsView.classList.remove("hidden");
            friendsView.classList.add("hidden");
        });
    }
});

/* Load incoming friend requests */
async function loadFriendRequests() {
    const requestsList = document.getElementById("friendRequestsList");

    try {
        const response = await fetch("/friends/requests");

        if (!response.ok) {
            requestsList.textContent = "Could not load friend requests.";
            return;
        }

        const requests = await response.json();
        requestsList.innerHTML = "";
        updateRequestCount(requests.length);

        if (requests.length === 0) {
            requestsList.textContent = "No pending friend requests.";
            return;
        }

        for (const request of requests) {
            const item = document.createElement("li");
            item.className = "mt-3 border-1 border-gray-600 rounded-lg p-2 bg-gray-200";

            const name = document.createElement("p");
            name.textContent = `${request.given_name} ${request.surname}`;

            const acceptButton = document.createElement("button");
            acceptButton.textContent = "Accept";
            acceptButton.className = "bg-gray-300 border-1 rounded-lg p-2 m-1 cursor-pointer";

            const declineButton = document.createElement("button");
            declineButton.textContent = "Decline";
            declineButton.className = "bg-gray-300 border-1 rounded-lg p-2 m-1 cursor-pointer";

            acceptButton.onclick = async function() {
                await respondToFriendRequest("accept", request.senderID);
            };

            declineButton.onclick = async function() {
                await respondToFriendRequest("decline", request.senderID);
            };

            item.appendChild(name);
            item.appendChild(acceptButton);
            item.appendChild(declineButton);
            requestsList.appendChild(item);
        }
    } catch (error) {
        console.error("Error loading friend requests:", error);
        requestsList.textContent = "Could not load friend requests.";
    }
}

/* Accept or decline a friend request */
async function respondToFriendRequest(action, senderID) {
    try {
        const response = await fetch(`/friends/${action}/${senderID}`, {
            method: "POST"
        });

       if (response.ok) {
            await loadFriendRequests();
            await loadFriends();
        }
        else {
            alert("Could not " + action + " friend request.");
        }
    } catch (error) {
        console.error("Friend request error:", error);
        alert("Something went wrong.");
    }
}

/* Load accepted friends */
async function loadFriends() {
    const friendsList = document.getElementById("friendsList");

    if (!friendsList) {
        return;
    }

    try {
        const response = await fetch("/friends/list");

        if (!response.ok) {
            friendsList.textContent = "Could not load friends.";
            return;
        }

        const friends = await response.json();

        friendsList.innerHTML = "";

        if (friends.length === 0) {
            friendsList.textContent = "No friends yet.";
            return;
        }


        for (const friend of friends) {
            const item = document.createElement("li");

            item.textContent =
            friend.given_name + " " + friend.surname;

            item.style.backgroundColor = "#e5e7eb";
            item.style.border = "1px solid #6b7280";
            item.style.borderRadius = "8px";
            item.style.padding = "10px";
            item.style.margin = "15px auto";
            item.style.width = "85%";
            item.style.textAlign = "center";
            item.style.boxSizing = "border-box";

            item.style.listStyle = "none";

            // Create Remove Friend button
            const removeButton = document.createElement("button");

            removeButton.textContent = "Remove";
            removeButton.style.display = "inline-block";
            removeButton.style.marginLeft = "8px";
            removeButton.style.padding = "4px 10px";
            removeButton.style.backgroundColor = "#d1d5db";
            removeButton.style.border = "1px solid #6b7280";
            removeButton.style.borderRadius = "5px";
            removeButton.style.cursor = "pointer";
            removeButton.style.fontSize = "12px";

            // Remove the selected friend
            removeButton.onclick = function() {
                removeFriend(friend.friendID);
};

            item.style.display = "flex";
            item.style.alignItems = "center";
            item.style.justifyContent = "space-between";
            item.style.gap = "6px";
            item.style.overflowWrap = "anywhere";

            // Add Remove button next to friend name
            item.appendChild(removeButton);

            // Add friend to Friends List
            friendsList.appendChild(item);


}

    } catch (error) {
        console.error("Error loading friends:", error);
        friendsList.textContent = "Could not load friends.";
    }
}


/* Remove an accepted friend */
async function removeFriend(friendID) {
    const confirmed = confirm("Do you want to remove this friend?");

    if (!confirmed) {
        return;
    }

    try {
        const response = await fetch("/friends/remove/" + friendID, {
            method: "POST"
        });

        if (response.ok) {
            await loadFriends();
        } else {
            alert("Could not remove friend.");
        }

    } catch (error) {
        console.error("Error removing friend:", error);
        alert("Something went wrong.");
    }
}



/* Load friend requests and accepted friends when homepage opens */
document.addEventListener("DOMContentLoaded", function() {
    loadFriendRequests();
    loadFriends();

    setInterval(async function() {
        await loadFriendRequests();
        await loadFriends();
    }, 3000);
});


/* Search users and send friend requests */
document.addEventListener("DOMContentLoaded", function() {
    const searchInput = document.getElementById("searchUsersBar");
    const searchResults = document.getElementById("searchResults");

    async function searchUsers() {
        const name = searchInput.value.trim();

        if (name === "") {
            alert("Please enter a name.");
            return;
        }

        searchResults.classList.remove("hidden");
        searchResults.textContent = "Searching...";

        try {
            const response = await fetch(
                "/profile/search?name=" + encodeURIComponent(name)
            );

            if (!response.ok) {
                searchResults.textContent = "Search failed.";
                return;
            }


            const count = document.createElement("div");
            const users = await response.json();
            searchResults.innerHTML = "";
            count.className = "search-result-count";
            count.textContent = users.length === 1
                 ? "1 result found"
                 : users.length + " results found";
            searchResults.appendChild(count);

            if (users.length === 0) {
                searchResults.textContent = "No users found.";
                return;
            }

            const loggedInUserId = Number(
                localStorage.getItem("loggedInUserId")
            );

            for (const user of users) {
                // Do not show the logged-in user's own account
                if (user.userID === loggedInUserId) {
                    continue;
                }

                const item = document.createElement("div");
                item.className = "search-result-item";

                const userName = document.createElement("span");
                userName.textContent =
                    user.given_name + " " + user.surname;

                userName.className = "search-result-name";

                
const addButton = document.createElement("button");
addButton.className = "search-result-button";

const status = user.friendshipStatus || "none";

if (status === "friends") {
    addButton.textContent = "Friends";
    addButton.disabled = true;

} else if (status === "pending") {
    addButton.textContent = "Pending";
    addButton.disabled = true;

} else if (status === "received") {
    addButton.textContent = "Accept Request";

    addButton.onclick = async function() {
        try {
            const result = await fetch(
                "/friends/accept/" + user.userID,
                { method: "POST" }
            );

            if (result.ok) {
                addButton.textContent = "Friends";
                addButton.disabled = true;

                await loadFriends();
                await loadFriendRequests();
            } else {
                alert("Could not accept friend request.");
            }
        } catch (error) {
            console.error("Accept request error:", error);
            alert("Something went wrong.");
        }
    };

} else {
    addButton.textContent = "Add Friend";

    addButton.onclick = async function() {
        try {
            const result = await fetch(
                "/friends/request/" + user.userID,
                { method: "POST" }
            );

            if (result.ok) {
                addButton.textContent = "Pending";
                addButton.disabled = true;
            } else {
                alert("Could not send friend request.");
            }
        } catch (error) {
            console.error("Friend request error:", error);
            alert("Something went wrong.");
        }
    };
}



            const avatar = document.createElement("div");
            avatar.className = "search-result-avatar";
            avatar.textContent = (
                (user.given_name || "").charAt(0) +
                (user.surname || "").charAt(0)
             ).toUpperCase();

                item.appendChild(userName);
                item.appendChild(addButton);
                searchResults.appendChild(item);
            }


        } catch (error) {
            console.error("Search error:", error);
            searchResults.textContent = "Search failed.";
        }
    }

    searchInput.addEventListener("keydown", function(event) {
        if (event.key === "Enter") {
            searchUsers();
        }
    });

    document.addEventListener("click", function(event) {
    if (!event.target.closest("#searchContainer")) {
        searchResults.classList.add("hidden");
    }
});

});

const friendsModal = document.getElementById("friendsModal");
const exitFriendsModal = document.getElementById("exitFriendsModal");
exitFriendsModal.addEventListener("click", () => {
    friendsModal.close();
});
const createPostModal = document.getElementById("createPostModal");
const exitPostModal = document.getElementById("exitPostModal");
exitPostModal.addEventListener("click", () => {
    createPostModal.close();
});
const editProfileModal = document.getElementById("editProfileModal");
const exitProfileModal = document.getElementById("exitProfileModal");
exitProfileModal.addEventListener("click", () => {
    editProfileModal.close();
});
const settingsModal = document.getElementById("settingsModal");
const exitSettingsModal = document.getElementById("closeSettingsModal");
exitSettingsModal.addEventListener("click", () => {
    settingsModal.close();
});