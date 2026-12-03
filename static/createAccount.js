/**********************************************************************
    ABSTRACT: createAccount.js

    DESCRIPTION:

        This file contains the functionality for the create account page.

**********************************************************************

    RESPONSIBILITIES:
        When you click submit on the create account form it grabs the fields and
        serves them to our backend through our api endpoints.

**********************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Rishi Kathram
26OCT2026:  Authored the createAccount.js file to create the
            API endpoints for our backend service.

PROGRAMMER: Kristofer Starkov
02DEC2026:  Added an abstract to the createAccount.js file.
            Added an invisible error message that appears when a user
            enters erroneous data into the create account form.

**********************************************************************/

let form = document.getElementById("signup-form");
let errorText = document.getElementById("signup-error");

form.onsubmit = async function(event) {
    event.preventDefault();
    errorText.classList.add("invisible");

    let firstName = document.getElementById("firstName").value;
    let lastName = document.getElementById("lastName").value;
    let email = document.getElementById("email").value;
    let password = document.getElementById("password").value;
    let confirmPassword = document.getElementById("confirmPassword").value;

    if (password !== confirmPassword) {
        errorText.textContent = "Passwords do not match.";
        errorText.classList.remove("invisible");
        return;
    }

    let user = {
        given_name: firstName,
        surname: lastName,
        email_address: email,
        password_hash: password
    };

    try {
        let response = await fetch("/user/register", {
            method: "POST",
            headers: {
                "Content-Type": "application/json"
            },
            body: JSON.stringify(user)
        });

        if (response.status === 201) {
            window.location.href = "/";
        } else {
            let errorMessage = await response.text();
            errorText.textContent = errorMessage || "Could not create account.";
            errorText.classList.remove("invisible");
        }
    } catch (error) {
        errorText.textContent = "Cannot connect to the server.";
        errorText.classList.remove("invisible");
    }
};