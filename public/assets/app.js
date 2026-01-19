const firebaseConfig = {
  apiKey: "AIzaSyCrZnwqTJiTP7YHaRWzlkUPp4NiPfM0GJU",
  authDomain: "fingerprintdoorlock-b7eb8.firebaseapp.com",
  databaseURL: "https://fingerprintdoorlock-b7eb8-default-rtdb.asia-southeast1.firebasedatabase.app",
  projectId: "fingerprintdoorlock-b7eb8",
  storageBucket: "fingerprintdoorlock-b7eb8.appspot.com",
  messagingSenderId: "173218695100",
  appId: "1:173218695100:web:300ddaf2d611c0b37e4db9"
};

firebase.initializeApp(firebaseConfig);
const db = firebase.database();

const ref = db.ref("attendance");

ref.on("value", snapshot => {
  const data = snapshot.val();
  let html = "";

  if (!data) {
    document.getElementById("attendance").innerHTML =
      "<p class='loading'>No attendance yet.</p>";
    return;
  }

  for (let date in data) {
    html += `
      <div class="day-card">
        <div class="day-title">📅 ${date}</div>
    `;

    for (let student in data[date]) {
      html += `<div class="student-box"><b>${student}</b><br>`;

      for (let ts in data[date][student]) {
        let rec = data[date][student][ts];

        html += `
          <div class="time-row">
            ⏰ ${rec.time} | ${rec.name} | ID: ${rec.student_id}
          </div>
        `;
      }

      html += "</div>";
    }

    html += "</div>";
  }

  document.getElementById("attendance").innerHTML = html;
});
