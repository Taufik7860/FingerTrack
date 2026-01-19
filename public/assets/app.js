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

let globalData = {};

db.ref("attendance").on("value", snap=>{
  globalData = snap.val() || {};
  renderData(globalData);
});

function renderData(data){
  let html="";

  for(let date in data){
    html += `<div class='day-card'><h3>📅 ${date}</h3>`;

    for(let id in data[date]){
      html += `<div class='student-box'><b>ID: ${id}</b><br>`;

      for(let t in data[date][id]){
        let r = data[date][id][t];
        html += `⏰ ${r.time} | <b>${r.name}</b> | ID: ${r.student_id}<br>`;
      }

      html += "</div>";
    }

    html += "</div>";
  }

  document.getElementById("attendance").innerHTML = html || "No attendance today.";
}

function filterData(){
  const q = document.getElementById("search").value.toLowerCase();
  let filtered = {};

  for(let date in globalData){
    filtered[date] = {};

    for(let id in globalData[date]){
      let keep = false;

      for(let t in globalData[date][id]){
        let r = globalData[date][id][t];

        if(r.name.toLowerCase().includes(q) || String(r.student_id).includes(q)){
          keep = true;
        }
      }

      if(keep){
        filtered[date][id] = globalData[date][id];
      }
    }

    if(Object.keys(filtered[date]).length === 0){
      delete filtered[date];
    }
  }

  renderData(filtered);
}
