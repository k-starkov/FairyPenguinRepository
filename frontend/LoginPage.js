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
        let response = await fetch("http://127.0.0.1:18080/api/login", {
            method: "POST",
            headers: {
                "Content-Type": "application/json"
            },
            body: JSON.stringify(user)
        });

        let result = await response.json();

        if (result.success) {
            alert("Login successful!");
             window.location.href = "homepage.html";
        } else {
            alert(result.message || "Invalid email or password");
        }

    } catch (error) {
        alert("Cannot connect to the server");
    }
};