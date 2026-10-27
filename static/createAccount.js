


let form = document.getElementById("signup-form");

form.onsubmit = async function(event) {
    event.preventDefault();
    

    let firstName = document.getElementById("firstName").value;
    let lastName = document.getElementById("lastName").value;
    let email = document.getElementById("email").value;
    let password = document.getElementById("password").value;
    let confirmPassword = document.getElementById("confirmPassword").value;

    if (password !== confirmPassword) {
        alert("Passwords do not match");
        return;
    }

    let user = {
        given_name: firstName,
        surname: lastName,
        email_address: email,
        password_hash: password
    };

    try {
        let response = await fetch("/api/register", {
            method: "POST",
            headers: {
                "Content-Type": "application/json"
            },
            body: JSON.stringify(user)
        });

        let result = await response.json();
        alert(result.message || "Registration failed");

    } catch (error) {
        alert("Cannot connect to the server");
    }
};