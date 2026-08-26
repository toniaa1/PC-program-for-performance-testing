pipeline {
    agent any
    
    tools {
        msbuild 'VS2026' 
    }
    
    stages {
        stage('Checkout Code') {
            steps {
                checkout scm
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