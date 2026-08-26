pipeline {
    agent any
    
    stages {
        stage('Checkout Code') {
            steps {
                checkout scm
            }
        }
        
        stage('Build Project') {
            steps {
                bat '"C:\\Program Files\\Microsoft Visual Studio\\18\\Community\\MSBuild\\Current\\Bin\\MSBuild.exe" scs_project.sln /p:Configuration=Release /p:Platform=x64'
            }
        }
        
        stage('Build Project') {
            steps {
                bat 'msbuild scs_project.sln /p:Configuration=Release /p:Platform=x64'
            }
        }
        
        stage('Run Tests') {
            steps {
                // Executes the Google Test binary
                bat 'x64\\Release\\Sample-Test1.exe'
            }
        }
    }
}