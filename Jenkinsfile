pipeline {
    agent any
    
    stages {
        stage('Checkout Code') {
            steps {
                checkout scm
            }
        }
        
        stage('Restore Packages') {
            steps {
                bat '"C:\\Program Files\\Microsoft Visual Studio\\18\\Community\\MSBuild\\Current\\Bin\\MSBuild.exe" scs_project.sln /t:Restore /p:Configuration=Release /p:Platform=x86'
            }
        }
        
        stage('Build Project') {
            steps {
                bat '"C:\\Program Files\\Microsoft Visual Studio\\18\\Community\\MSBuild\\Current\\Bin\\MSBuild.exe" scs_project.sln /p:Configuration=Release /p:Platform=x86'
            }
        }
        
        stage('Run Tests') {
            steps {
                bat 'Release\\Sample-Test1.exe'
            }
        }
    }
}