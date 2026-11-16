/************************************************************
    ABSTRACT: homePage.js

    DESCRIPTION:

        This JavaScript file applies functionality to homePage.html

*************************************************************
    RESPONSIBILITIES:
        ("DOMContentLoaded")    - Checks the localStorage for a loggedInUserID passed from the login.
                                  If there is no userID, it redirects back to the LoginPage.html.
                                  It gets the /user/profile/<int> CROW_ROUTE to load the users profile details.

        ("saveBioButton")       - Adds functionality to the bio button. Targets the "loggedInUser" from localStorage
                                  redirects to the /user/profile/update_bio CROW_ROUTE to update and store user bio.

        ("logoutButton")        - When the logout button is clicked, it deletes the loggedInUserID from local storage,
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

            document.getElementById("loggedInUserName").innerText = user.display_name || "No Name";
            document.getElementById("loggedInUserBio").value = user.user_bio || "";

            if (user.profile_picture) {
                const pfp = document.getElementById("loggedInUserProfilePic");
                pfp.src = user.profile_picture.replace("./profile_pictures/", "/profile/pictures/");
                pfp.classList.remove("hidden");
}
        }
    } catch (error) {
        console.error("Error loading user profile details:", error);
    }

    document.getElementById("saveBioButton").onclick = async function() {
        let updatedBio = document.getElementById("loggedInUserBio").value;
        let activeUserID = localStorage.getItem("loggedInUserID");

        try {
            let response = await fetch('/profile/update_bio', {
                method: 'POST',
                headers: {
                    'Content-Type': 'application/json'
                },
                body: JSON.stringify({
                    userID: parseInt(userID),
                    user_bio: updatedBio
                })
            });

            let statusMsg = document.getElementById("bioStatusMessage");
            if (response.ok) {
                statusMsg.style.color = "green";
                statusMsg.innerText = "Bio updated!";
                statusMsg.style.display = "inline";
                setTimeout(() => statusMsg.style.display = "none", 3000);
            } else {
                statusMsg.style.color = "red";
                statusMsg.innerText = "Error updating bio.";
                statusMsg.style.display = "inline";
            }
        } catch (error) {
            console.error("Fetch operation failed completely inside browser:", error);
        }
    };

    let selectedFile = null;
     {
        console.log("page is fully loaded");
        const imageArea = document.getElementById("dragAndDrop");

        imageArea.addEventListener("dragover", (e) => {
            e.preventDefault();           
            e.dataTransfer.dropEffect = "copy";
        });

        imageArea.addEventListener("drop", (e) => {
            e.preventDefault();
            const items = Array.from(e.dataTransfer.items);
            if (items.length === 0) {
                return;
            }

            items.forEach((item, i) => {
                if (item.kind === "file") {
                    const file = item.getAsFile();

                    if (!file.type.startsWith("image/")) {
                        alert("Please drop an image file.");
                        return;
                    }

                    selectedFile = file;

                    const pfp = document.getElementById("loggedInUserProfilePic");
                    pfp.src = URL.createObjectURL(file);
                    pfp.alt = file.name;
                    pfp.classList.remove("hidden");

                    const saveButton = document.getElementById("uploadPfpButton");

                    imageArea.insertBefore(pfp, saveButton);
                }
            });
        });
    };

    document.getElementById("uploadPfpButton").onclick = async function() {
            if (!selectedFile) {
        alert("Please select an image first.");
        return;
    }
        pfpImage = document.getElementById("loggedInUserProfilePic");
        let updatedPFP = pfpImage.src;
        let activeUserID = localStorage.getItem("loggedInUserId");

        const formData = new FormData();
        formData.append("userID", activeUserID);
        formData.append("profile_picture", selectedFile);

        try {
            let response = await fetch('/profile/upload_profile_pic', {
                method: 'POST',
                body: formData
            });

            let statusMsg = document.getElementById("pfpStatusMessage");
            if (response.ok) {                
                selectedFile = null;
                statusMsg.style.color = "green";
                statusMsg.innerText = "Profile picture updated!";
                statusMsg.style.display = "inline";
                setTimeout(() => statusMsg.style.display = "none", 3000);
            } else {
                statusMsg.style.color = "red";
                statusMsg.innerText = "Error updating profile picture.";
                statusMsg.style.display = "inline";
            }
        } catch (error) {
            console.error("Fetch operation failed completely inside browser:", error);
        }
    };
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
