/**********************************************************************
    ABSTRACT: LoginPage.js

    DESCRIPTION:

        This file contains the functionality for the login page.

**********************************************************************

    RESPONSIBILITIES:
        When you click submit on the login-form it grabs the fields and
        serves them to our backend through our api endpoints.

**********************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Rishi Kathram
26OCT2026:  Authored the LoginPage.js file to create the
            API endpoints for our backend service.

PROGRAMMER: Kristofer Starkov
8NOV2026:   Adjusted the "response.ok" to allow localStorage for user session,
            and adjusted the JavaScript to check if the server responded
            with status codes rather than the backend serving 'success' messages.

PROGRAMMER: Andrew Ngo
01DEC2026:  Removed light/dark mode toggle

**********************************************************************/

let form = document.getElementById("login-form");

form.onsubmit = async function(event) {
    event.preventDefault();

    let email = document.getElementById("email").value;
    let password = document.getElementById("password").value;

    let user = {
        email_address: email,
        password_hash: password
    };

    try {
        let response = await fetch("/user/login", {
            method: "POST",
            headers: {
                "Content-Type": "application/json"
            },
            body: JSON.stringify(user)
        });

        if (response.ok) {
            let userData = await response.json();
            localStorage.setItem("loggedInUserId", userData.userID);
            alert("Login successful!");
            window.location.href = "/home";
        } else {
            let errorMessage = await response.text();
            alert(errorMessage || "Invalid email or password");
        }
    } catch (error) {
        alert("Cannot connect to the server");
    }
};
